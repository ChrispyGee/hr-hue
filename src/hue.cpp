#include "hue.h"
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

static SemaphoreHandle_t g_mu;
static String g_ip, g_key;
static uint16_t g_transition = 1000;
static HueTarget g_target;
static String g_lastBody[kHueMaxCmds];  // last body sent per light id
static String g_lastId[kHueMaxCmds];
static bool g_ok = false;
static bool g_checkNow = false;  // ask the worker to verify the bridge soon (after a config change)
static uint32_t g_cfgGen = 0;    // bumped by hueConfigure(); worker resets its private cache on change
static String g_err;
static uint32_t g_lastSend = 0;
static uint32_t g_retryAt = 0;

static const uint32_t kStatePollMs = 2500;   // how often to read which lights are on
static const uint32_t kMinIntervalMs = 400;  // bridge allows ~10 light cmds/s; stay well under

static int request(const char* method, const String& ip, const String& path,
                   const String& key, const String& body, String* resp,
                   bool https = true) {
  WiFiClientSecure sc;
  WiFiClient pc;
  HTTPClient http;
  http.setTimeout(4000);
  http.setConnectTimeout(3000);
  bool ok;
  if (https) {
    sc.setInsecure();  // bridge uses a private Signify CA; LAN-only traffic
    ok = http.begin(sc, ip, 443, path, true);
  } else {
    ok = http.begin(pc, ip, 80, path);
  }
  if (!ok) return -1;
  if (key.length()) http.addHeader("hue-application-key", key);
  if (body.length()) http.addHeader("Content-Type", "application/json");
  int code = http.sendRequest(method, body);
  if (resp && code > 0) *resp = http.getString();
  http.end();
  return code;
}

static void rgbToXy(uint32_t rgb, float& x, float& y) {
  auto lin = [](float v) {
    return v > 0.04045f ? powf((v + 0.055f) / 1.055f, 2.4f) : v / 12.92f;
  };
  float r = lin(((rgb >> 16) & 255) / 255.0f);
  float g = lin(((rgb >> 8) & 255) / 255.0f);
  float b = lin((rgb & 255) / 255.0f);
  float X = r * 0.4124f + g * 0.3576f + b * 0.1805f;
  float Y = r * 0.2126f + g * 0.7152f + b * 0.0722f;
  float Z = r * 0.0193f + g * 0.1192f + b * 0.9505f;
  float s = X + Y + Z;
  if (s <= 0) { x = 0.3127f; y = 0.3290f; return; }
  x = X / s;
  y = Y / s;
}

static void addXy(JsonObject o, uint32_t rgb) {
  float x, y;
  rgbToXy(rgb, x, y);
  JsonObject xy = o["color"]["xy"].to<JsonObject>();
  xy["x"] = x;
  xy["y"] = y;
}

static String buildBody(const HueCmd& c, uint16_t transitionMs) {
  JsonDocument d;
  if (c.kind == HK_ONOFF) {
    d["on"]["on"] = c.on;
  } else {
    // Colour, gradient and brightness updates never switch a light on: the worker only sends them to lights
    // that are already on, and the body deliberately has no "on" field. Brightness 0 switches the light off.
    if (c.bri == 0) {
      d["on"]["on"] = false;
    } else {
      d["dimming"]["brightness"] = c.bri;
      if (c.kind == HK_COLOUR || (c.kind == HK_GRADIENT && c.n <= 1)) {
        addXy(d.as<JsonObject>(), c.rgb[0]);
      } else if (c.kind == HK_GRADIENT) {
        JsonArray pts = d["gradient"]["points"].to<JsonArray>();
        for (int i = 0; i < c.n; i++) addXy(pts.add<JsonObject>(), c.rgb[i]);
      }
    }
    d["dynamics"]["duration"] = transitionMs;
  }
  String s;
  serializeJson(d, s);
  return s;
}

static bool putLight(const String& ip, const String& key, const String& id,
                     const String& body, String& err) {
  String resp;
  int code = request("PUT", ip, "/clip/v2/resource/light/" + id, key, body, &resp);
  if (code >= 200 && code < 300) return true;
  err = "HTTP " + String(code) + (resp.length() ? ": " + resp.substring(0, 120) : "");
  return false;
}

// Reads which of the targeted lights are currently on. on[i] = 1 on, 0 off, -1 unknown.
static bool fetchOnStates(const String& ip, const String& key, const HueTarget& t, int8_t* on) {
  for (int i = 0; i < kHueMaxCmds; i++) on[i] = -1;
  String resp;
  if (request("GET", ip, "/clip/v2/resource/light", key, "", &resp) != 200) return false;
  JsonDocument filter;
  filter["data"][0]["id"] = true;
  filter["data"][0]["on"]["on"] = true;
  JsonDocument doc;
  if (deserializeJson(doc, resp, DeserializationOption::Filter(filter))) return false;
  for (JsonVariant l : doc["data"].as<JsonArray>()) {
    const char* id = l["id"] | "";
    if (!l["on"]["on"].is<bool>()) continue;
    for (int i = 0; i < t.count; i++)
      if (!strcmp(t.cmd[i].id, id)) on[i] = l["on"]["on"].as<bool>() ? 1 : 0;
  }
  return true;
}

static int slotFor(const char* id) {
  for (int i = 0; i < kHueMaxCmds; i++) if (g_lastId[i] == id) return i;
  for (int i = 0; i < kHueMaxCmds; i++) if (g_lastId[i].length() == 0) { g_lastId[i] = id; return i; }
  return -1;
}

static void worker(void*) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(150));
    if (WiFi.status() != WL_CONNECTED) continue;
    uint32_t now = millis();
    xSemaphoreTake(g_mu, portMAX_DELAY);
    uint32_t retryAt = g_retryAt;
    uint32_t lastSend = g_lastSend;
    uint32_t cfgGen = g_cfgGen;
    HueTarget t = g_target;
    String ip = g_ip, key = g_key;
    uint16_t tr = g_transition;
    xSemaphoreGive(g_mu);
    if ((int32_t)(now - retryAt) < 0 || (uint32_t)(now - lastSend) < kMinIntervalMs) continue;
    if (!ip.length() || !key.length()) continue;

    // Colour-type lights are only touched while they are on, so poll their power state.
    static int8_t on[kHueMaxCmds];
    static uint32_t statesAt = 0;
    static uint32_t seenGen = 0;
    if (cfgGen != seenGen) {
      seenGen = cfgGen;
      for (int i = 0; i < kHueMaxCmds; i++) { g_lastBody[i] = ""; g_lastId[i] = ""; on[i] = -1; }
      statesAt = 0;
    }
    bool needStates = false;
    for (int i = 0; i < t.count; i++)
      if (t.cmd[i].kind != HK_NONE && t.cmd[i].kind != HK_ONOFF && t.cmd[i].id[0]) needStates = true;
    if (needStates && (uint32_t)(now - statesAt) >= kStatePollMs) {
      statesAt = now;
      if (!fetchOnStates(ip, key, t, on)) {  // states stay unknown, so no light is touched this round
        xSemaphoreTake(g_mu, portMAX_DELAY);
        g_ok = false;
        g_err = "Cannot read light state from bridge";
        xSemaphoreGive(g_mu);
      } else {  // the bridge answered: that counts as OK even when every light is off and nothing is sent
        xSemaphoreTake(g_mu, portMAX_DELAY);
        g_ok = true;
        g_err = "";
        xSemaphoreGive(g_mu);
      }
    } else if (!needStates) {
      for (int i = 0; i < kHueMaxCmds; i++) on[i] = -1;
    }

    // With nothing to poll (no colour lights, or everything is quiet) the bridge would never be exercised, so the
    // page could not say whether it is reachable. Check it every 10 s with a tiny request.
    static uint32_t pingAt = 0;
    bool checkNow = false;
    if (!needStates) {
      xSemaphoreTake(g_mu, portMAX_DELAY);
      if (g_checkNow) { checkNow = true; g_checkNow = false; }
      xSemaphoreGive(g_mu);
    }
    if (!needStates && (checkNow || (uint32_t)(now - pingAt) >= 10000)) {
      pingAt = now;
      int code = request("GET", ip, "/clip/v2/resource/bridge", key, "", nullptr);
      xSemaphoreTake(g_mu, portMAX_DELAY);
      if (code == 200) { g_ok = true; g_err = ""; }
      else {
        g_ok = false;
        g_err = code == 403 ? "Bridge refused the key (pair again)" : code > 0 ? "Bridge answered HTTP " + String(code) : "Bridge not reachable";
      }
      xSemaphoreGive(g_mu);
    }

    String err;
    bool sent = false, fail = false;
    for (int i = 0; i < t.count && !fail; i++) {
      const HueCmd& c = t.cmd[i];
      if (c.kind == HK_NONE || !c.id[0]) continue;
      int slot = slotFor(c.id);
      if (slot < 0) continue;
      if (c.kind != HK_ONOFF) {
        if (on[i] != 1) {                // off or unknown: leave it alone
          if (on[i] == 0) g_lastBody[slot] = "";  // when it is switched on, send the current state straight away
          continue;
        }
      }
      String body = buildBody(c, tr);
      if (body == g_lastBody[slot]) continue;
      if (putLight(ip, key, c.id, body, err)) g_lastBody[slot] = body;
      else fail = true;
      sent = true;
      vTaskDelay(pdMS_TO_TICKS(80));  // pace requests to the bridge
    }

    if (sent) {
      uint32_t done = millis();
      xSemaphoreTake(g_mu, portMAX_DELAY);
      g_lastSend = done;
      g_ok = !fail;
      if (fail) { g_err = err; g_retryAt = done + 3000; Serial.println("hue: " + err); }
      else { g_err = ""; }
      xSemaphoreGive(g_mu);
    }
  }
}

void hueBegin() {
  g_mu = xSemaphoreCreateMutex();
  xTaskCreate(worker, "hue", 8192, nullptr, 1, nullptr);
}

void hueConfigure(const String& ip, const String& key, uint16_t transitionMs) {
  xSemaphoreTake(g_mu, portMAX_DELAY);
  g_ip = ip; g_key = key; g_transition = transitionMs;
  g_cfgGen++;  // tell the worker to reset its private cache and force resend
  g_retryAt = 0;
  g_ok = false;
  g_err = "";
  g_checkNow = true;
  xSemaphoreGive(g_mu);
}

void hueSetTarget(const HueTarget& t) {
  xSemaphoreTake(g_mu, portMAX_DELAY);
  g_target = t;
  xSemaphoreGive(g_mu);
}

HueStatus hueStatus() {
  HueStatus s;
  xSemaphoreTake(g_mu, portMAX_DELAY);
  s.configured = g_ip.length() && g_key.length();
  s.ok = g_ok;
  s.lastError = g_err;
  s.lastSendMs = g_lastSend;
  xSemaphoreGive(g_mu);
  return s;
}

bool huePair(const String& ip, String& keyOut, String& err) {
  String resp;
  int code = request("POST", ip, "/api", "", "{\"devicetype\":\"hr-hue#esp32\"}", &resp);
  if (code <= 0) { err = "Cannot reach bridge at " + ip; return false; }
  JsonDocument d;
  if (deserializeJson(d, resp)) { err = "Unexpected reply from bridge"; return false; }
  JsonVariant r = d[0];
  if (!r["success"]["username"].isNull()) {
    keyOut = r["success"]["username"].as<String>();
    return true;
  }
  err = r["error"]["description"] | "Pairing failed";
  return false;
}

bool hueListLights(const String& ip, const String& key, String& jsonOut, String& err) {
  String resp;
  int code = request("GET", ip, "/clip/v2/resource/light", key, "", &resp);
  if (code != 200) { err = "HTTP " + String(code); return false; }
  JsonDocument in;
  if (deserializeJson(in, resp)) { err = "Bad JSON from bridge"; return false; }
  JsonDocument out;
  JsonArray a = out.to<JsonArray>();
  for (JsonVariant l : in["data"].as<JsonArray>()) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = l["id"];
    o["name"] = l["metadata"]["name"];
    o["archetype"] = l["metadata"]["archetype"];
    o["gradient"] = !l["gradient"].isNull();
    o["color"] = !l["color"].isNull();
    o["dimming"] = !l["dimming"].isNull();
    o["points"] = l["gradient"]["points_capable"] | 0;
  }
  serializeJson(out, jsonOut);
  return true;
}

bool hueDiscover(String& ipOut) {
  int n = MDNS.queryService("hue", "tcp");
  if (n <= 0) return false;
  ipOut = MDNS.address(0).toString();
  return true;
}
