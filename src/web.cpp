#include "web.h"
#include <ArduinoJson.h>
#include <WebServer.h>
#include <Update.h>
#include <WiFi.h>
#include "app.h"
#include "config.h"
#include "hr_ble.h"
#include "hue.h"
#include "index_html.h"
#include "build_info.h"

static WebServer server(80);

static bool auth() {
  if (g_cfg.uiPass.length() == 0) return true;
  if (server.authenticate("admin", g_cfg.uiPass.c_str())) return true;
  server.requestAuthentication();
  return false;
}

static void sendJson(JsonDocument& d, int code = 200) {
  String s;
  serializeJson(d, s);
  server.send(code, "application/json", s);
}

static void sendMsg(bool ok, const String& msg, int code = 200) {
  JsonDocument d;
  d["ok"] = ok;
  d["message"] = msg;
  sendJson(d, code);
}

static bool body(JsonDocument& d) {
  return !deserializeJson(d, server.arg("plain"));
}

static void handleStatus() {
  if (!auth()) return;
  JsonDocument d;
  d["bpm"] = g_live.bpm;
  d["signal"] = g_live.signal;
  d["zone"] = g_live.zone;
  JsonArray oo = d["outOn"].to<JsonArray>();
  for (int i = 0; i < g_cfg.nOutputs; i++) oo.add(g_live.outOn[i]);
  d["sim"] = g_live.simEnabled;
  JsonObject dm = d["demo"].to<JsonObject>();
  dm["on"] = g_live.demoOn;
  dm["step"] = g_live.demoStep;
  dm["steps"] = g_live.demoSteps;
  dm["elapsed"] = g_live.demoElapsedMs / 1000;
  dm["total"] = g_live.demoTotalMs / 1000;
  d["fw"] = FW_BUILD;
  d["version"] = FW_VERSION;
  d["git"] = FW_GIT;
  d["bleConnected"] = hrBleConnected();
  d["watch"] = hrBleDeviceName();
  d["wifi"] = WiFi.status() == WL_CONNECTED;
  d["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  d["ap"] = WiFi.status() != WL_CONNECTED;
  HueStatus h = hueStatus();
  d["hueConfigured"] = h.configured;
  d["hueIp"] = g_cfg.hueIp;
  d["hueOk"] = h.ok;
  d["hueError"] = h.lastError;
  JsonArray th = d["thresholds"].to<JsonArray>();
  for (int i = 0; i < 5; i++) th.add((int)(g_cfg.pct[i] * g_cfg.maxHr / 100.0f + 0.5f));
  sendJson(d);
}

static void handleGetConfig() {
  if (!auth()) return;
  JsonDocument d;
  configToJson(g_cfg, d, true);
  sendJson(d);
}

static void handlePostConfig() {
  if (!auth()) return;
  JsonDocument d;
  if (!body(d)) return sendMsg(false, "Invalid JSON", 400);
  bool wifiChanged = (d["wifi"]["ssid"].is<const char*>() &&
                      d["wifi"]["ssid"].as<String>() != g_cfg.wifiSsid) ||
                     (d["wifi"]["pass"].is<const char*>() &&
                      d["wifi"]["pass"].as<const char*>()[0] != '\0');
  configFromJson(g_cfg, d.as<JsonVariantConst>());
  if (!configSave(g_cfg)) return sendMsg(false, "Could not save config", 500);
  applyConfig();
  sendMsg(true, wifiChanged ? "Saved. Wi-Fi changed: reboot to apply." : "Saved.");
}

static void handleDevices() {
  if (!auth()) return;
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (auto& s : hrBleSeen()) {
    JsonObject o = a.add<JsonObject>();
    o["name"] = s.name;
    o["addr"] = s.addr;
    o["rssi"] = s.rssi;
  }
  sendJson(d);
}

static void handleRescan() {
  if (!auth()) return;
  hrBleRescan();
  sendMsg(true, "Rescanning");
}

static void handleHueDiscover() {
  if (!auth()) return;
  String ip;
  if (hueDiscover(ip)) {
    JsonDocument d;
    d["ok"] = true;
    d["ip"] = ip;
    sendJson(d);
  } else {
    sendMsg(false, "No bridge found via mDNS. Enter its IP manually (see the Hue app or your router).");
  }
}

static void handleHuePair() {
  if (!auth()) return;
  JsonDocument d;
  if (!body(d)) return sendMsg(false, "Invalid JSON", 400);
  String ip = d["ip"] | "";
  if (!ip.length()) return sendMsg(false, "Enter the bridge IP first");
  String key, err;
  if (!huePair(ip, key, err)) return sendMsg(false, err);
  g_cfg.hueIp = ip;
  g_cfg.hueKey = key;
  applyConfig();
  if (!configSave(g_cfg)) return sendMsg(false, "Paired, but could not save config", 500);
  sendMsg(true, "Paired and saved.");
}

static void handleHueLights() {
  if (!auth()) return;
  String out, err;
  if (!g_cfg.hueIp.length() || !g_cfg.hueKey.length()) return sendMsg(false, "Pair with the bridge first");
  if (!hueListLights(g_cfg.hueIp, g_cfg.hueKey, out, err)) return sendMsg(false, err);
  server.send(200, "application/json", out);
}

static void handleTest() {
  if (!auth()) return;
  JsonDocument d;
  if (!body(d)) return sendMsg(false, "Invalid JSON", 400);
  g_live.testZone = d["zone"] | -2;
  g_live.testPlug = d["plug"] | -1;
  int sec = constrain((int)(d["seconds"] | 15), 1, 300);
  g_live.testUntil = (g_live.testZone == -2 && g_live.testPlug == -1) ? 0 : millis() + sec * 1000UL;
  if (g_live.testUntil) g_live.demoCmd = 2;  // a manual test takes over from a running demo
  sendMsg(true, "Test active");
}

static void handleDemo() {
  if (!auth()) return;
  JsonDocument d;
  if (!body(d)) return sendMsg(false, "Invalid JSON", 400);
  String a = d["action"] | "start";
  if (a == "stop") {
    g_live.demoCmd = 2;
    return sendMsg(true, "Demo stopped");
  }
  g_live.demoHoldSec = d["hold"] | 8;
  g_live.demoCmd = 1;
  sendMsg(true, "Demo started");
}

static void handleSim() {
  if (!auth()) return;
  JsonDocument d;
  if (!body(d)) return sendMsg(false, "Invalid JSON", 400);
  g_live.simEnabled = d["enabled"] | false;
  g_live.simBpm = constrain((int)(d["bpm"] | 120), 30, 230);
  sendMsg(true, "OK");
}

static void handleReboot() {
  if (!auth()) return;
  sendMsg(true, "Rebooting");
  delay(300);
  ESP.restart();
}

// --- Over-the-air firmware update: POST the application image (firmware.bin) as multipart form data.
static bool g_updStarted = false;
static bool g_updAuthOk = false;
static String g_updErr;

static void handleUpdateUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    g_updStarted = true;
    g_updErr = "";
    g_updAuthOk = g_cfg.uiPass.length() == 0 || server.authenticate("admin", g_cfg.uiPass.c_str());
    if (!g_updAuthOk) return;
    hrBlePause(true);  // free the radio so the upload does not stall
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) g_updErr = Update.errorString();
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!g_updAuthOk || g_updErr.length()) return;
    // The first chunk must be an application image: the app descriptor magic (0xABCD5432) sits at offset 32.
    // This rejects the merged factory image and other non-application files.
    if (up.totalSize == 0) {
      bool ok = up.currentSize >= 36 && up.buf[0] == 0xE9 && up.buf[32] == 0x32 && up.buf[33] == 0x54 &&
                up.buf[34] == 0xCD && up.buf[35] == 0xAB;
      if (!ok) {
        g_updErr = "Not an application image. Upload the *-app.bin image (not a *-factory.bin image)";
        Update.abort();
        return;
      }
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) g_updErr = Update.errorString();
  } else if (up.status == UPLOAD_FILE_END) {
    if (g_updAuthOk && !g_updErr.length() && !Update.end(true)) g_updErr = Update.errorString();
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    if (g_updAuthOk) hrBlePause(false);
    g_updStarted = false;
    g_updAuthOk = false;
    g_updErr = "";
  }
}

static void handleUpdateDone() {
  bool started = g_updStarted;
  bool authOk = g_updAuthOk;
  String err = g_updErr;
  g_updStarted = false;
  g_updAuthOk = false;
  g_updErr = "";
  if (started && authOk && err.length()) hrBlePause(false);  // failed: resume scanning
  if (!started) {
    if (!auth()) return;
    return sendMsg(false, "No firmware file uploaded", 400);
  }
  if (!authOk) return sendMsg(false, "Unauthorized", 401);
  if (err.length()) return sendMsg(false, "Update failed: " + err, 400);
  sendMsg(true, "Update written, rebooting");
  delay(500);
  ESP.restart();
}

void webBegin() {
  server.on("/", HTTP_GET, [] {
    if (!auth()) return;
    server.send_P(200, "text/html", INDEX_HTML);
  });
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/devices", HTTP_GET, handleDevices);
  server.on("/api/rescan", HTTP_POST, handleRescan);
  server.on("/api/hue/discover", HTTP_GET, handleHueDiscover);
  server.on("/api/hue/pair", HTTP_POST, handleHuePair);
  server.on("/api/hue/lights", HTTP_GET, handleHueLights);
  server.on("/api/test", HTTP_POST, handleTest);
  server.on("/api/sim", HTTP_POST, handleSim);
  server.on("/api/demo", HTTP_POST, handleDemo);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.on("/api/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  server.on("/favicon.ico", HTTP_GET, [] { server.send(204); });  // the page supplies its own icon
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void webLoop() { server.handleClient(); }
