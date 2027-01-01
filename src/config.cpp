#include "config.h"
#include <LittleFS.h>
#include "patterns.h"
#include "zones.h"

Config g_cfg;

static void pal(Palette& p, uint8_t bri, std::initializer_list<uint32_t> cols) {
  p.bri = bri;
  p.n = 0;
  for (uint32_t c : cols) if (p.n < 5) p.rgb[p.n++] = c;
}

void configDefaults(Config& c) {
  c = Config();
  pal(c.zones[0], 30, {0x2030ff});
  pal(c.zones[1], 50, {0x0040ff, 0x00c0ff});
  pal(c.zones[2], 60, {0x00c0ff, 0x00ff60});
  pal(c.zones[3], 70, {0x00ff40, 0xffff00});
  pal(c.zones[4], 80, {0xffc000, 0xff6000});
  pal(c.zones[5], 100, {0xff6000, 0xff0000});
  pal(c.noSignal, 15, {0x9020ff});
}

static String hex(uint32_t v) {
  char b[8];
  snprintf(b, sizeof b, "#%06x", (unsigned)(v & 0xffffff));
  return String(b);
}

static uint32_t parseHex(const char* s, uint32_t def) {
  if (!s) return def;
  if (*s == '#') s++;
  char* end;
  unsigned long v = strtoul(s, &end, 16);
  return (end == s) ? def : (uint32_t)(v & 0xffffff);
}

static void palToJson(const Palette& p, JsonObject o) {
  o["bri"] = p.bri;
  o["pattern"] = patternName(p.pattern);
  JsonArray a = o["colors"].to<JsonArray>();
  for (int i = 0; i < p.n; i++) a.add(hex(p.rgb[i]));
}

static void palFromJson(Palette& p, JsonVariantConst v) {
  if (v.isNull()) return;
  if (!v["bri"].isNull()) p.bri = constrain((int)v["bri"], 0, 100);
  if (!v["pattern"].isNull()) p.pattern = patternFromName(v["pattern"] | "gradient");
  JsonArrayConst a = v["colors"];
  if (!a.isNull() && a.size() > 0) {
    p.n = 0;
    for (JsonVariantConst c : a) {
      if (p.n >= 5) break;
      p.rgb[p.n++] = parseHex(c | "", 0xffffff);
    }
  }
}

static const char* kModeNames[] = {"gradient", "colour", "brightness", "onoff"};

void configToJson(const Config& c, JsonDocument& d, bool forUi) {
  JsonObject w = d["wifi"].to<JsonObject>();
  w["ssid"] = c.wifiSsid;
  JsonObject ui = d["ui"].to<JsonObject>();
  JsonObject h = d["hue"].to<JsonObject>();
  h["ip"] = c.hueIp;
  h["transitionMs"] = c.transitionMs;
  if (forUi) {
    w["passSet"] = c.wifiPass.length() > 0;
    ui["passSet"] = c.uiPass.length() > 0;
    h["keySet"] = c.hueKey.length() > 0;
  } else {
    w["pass"] = c.wifiPass;
    ui["password"] = c.uiPass;
    h["key"] = c.hueKey;
  }
  d["led"]["level"] = c.ledLevel;
  JsonObject wa = d["watch"].to<JsonObject>();
  wa["addr"] = c.watchAddr;
  wa["name"] = c.watchName;
  JsonObject hr = d["hr"].to<JsonObject>();
  hr["max"] = c.maxHr;
  JsonArray pc = hr["pct"].to<JsonArray>();
  for (int i = 0; i < 5; i++) pc.add(c.pct[i]);
  hr["hyst"] = c.hyst;
  hr["dwellSec"] = c.dwellSec;
  hr["timeoutSec"] = c.timeoutSec;
  JsonArray z = d["zones"].to<JsonArray>();
  for (int i = 0; i < 6; i++) palToJson(c.zones[i], z.add<JsonObject>());
  palToJson(c.noSignal, d["noSignal"].to<JsonObject>());
  JsonArray oa = d["outputs"].to<JsonArray>();
  for (int i = 0; i < c.nOutputs; i++) {
    const Output& o = c.outputs[i];
    JsonObject j = oa.add<JsonObject>();
    j["id"] = o.id;
    j["name"] = o.name;
    j["mode"] = kModeNames[o.mode];
    j["points"] = o.points;
    j["pick"] = o.pick;
    j["briFollow"] = o.briFollow;
    j["minBri"] = o.minBri;
    j["maxBri"] = o.maxBri;
    j["minBpm"] = o.minBpm;
    j["maxBpm"] = o.maxBpm;
    j["onBpm"] = o.onBpm;
    j["offBpm"] = o.offBpm;
    j["dwellSec"] = o.dwellSec;
    j["noSignal"] = o.noSignal;
  }
}

static void setStr(String& dst, JsonVariantConst v, bool keepIfEmpty = false) {
  if (v.isNull()) return;
  String s = v.as<String>();
  if (keepIfEmpty && s.length() == 0) return;
  dst = s;
}

void configFromJson(Config& c, JsonVariantConst d) {
  setStr(c.wifiSsid, d["wifi"]["ssid"]);
  setStr(c.wifiPass, d["wifi"]["pass"], true);
  setStr(c.uiPass, d["ui"]["password"], true);
  setStr(c.hueIp, d["hue"]["ip"]);
  setStr(c.hueKey, d["hue"]["key"], true);
  if (!d["hue"]["transitionMs"].isNull())
    c.transitionMs = constrain((int)d["hue"]["transitionMs"], 0, 10000);
  if (!d["led"]["level"].isNull()) c.ledLevel = constrain((int)d["led"]["level"], 0, 3);
  setStr(c.watchAddr, d["watch"]["addr"]);
  setStr(c.watchName, d["watch"]["name"]);
  JsonVariantConst hr = d["hr"];
  if (!hr["max"].isNull()) c.maxHr = constrain((int)hr["max"], 100, 230);
  JsonArrayConst pc = hr["pct"];
  if (pc.size() == 5) {
    for (int i = 0; i < 5; i++) c.pct[i] = pc[i].as<float>();
    sanitizeZonePct(c.pct);
  }
  if (!hr["hyst"].isNull()) c.hyst = constrain((int)hr["hyst"], 0, 20);
  if (!hr["dwellSec"].isNull()) c.dwellSec = constrain((int)hr["dwellSec"], 0, 60);
  if (!hr["timeoutSec"].isNull()) c.timeoutSec = constrain((int)hr["timeoutSec"], 2, 120);
  JsonArrayConst z = d["zones"];
  for (int i = 0; i < 6 && i < (int)z.size(); i++) palFromJson(c.zones[i], z[i]);
  palFromJson(c.noSignal, d["noSignal"]);
  JsonArrayConst oa = d["outputs"];
  if (!oa.isNull()) {
    c.nOutputs = 0;
    for (JsonVariantConst j : oa) {
      if (c.nOutputs >= kMaxOutputs) break;
      Output o;
      o.id = j["id"] | "";
      if (!o.id.length()) continue;
      o.name = j["name"] | "";
      const char* m = j["mode"] | "gradient";
      for (int k = 0; k < 4; k++) if (!strcmp(m, kModeNames[k])) o.mode = k;
      o.points = constrain((int)(j["points"] | 5), 2, 5);
      o.pick = constrain((int)(j["pick"] | 0), 0, 2);
      o.briFollow = (j["briFollow"] | 0) ? 1 : 0;
      o.minBri = constrain((int)(j["minBri"] | 10), 0, 100);
      o.maxBri = constrain((int)(j["maxBri"] | 100), 0, 100);
      o.minBpm = j["minBpm"] | 90;
      o.maxBpm = j["maxBpm"] | 170;
      if (o.maxBpm <= o.minBpm) o.maxBpm = o.minBpm + 1;
      o.onBpm = constrain((int)(j["onBpm"] | 150), 30, 230);
      o.offBpm = constrain((int)(j["offBpm"] | 140), 29, 229);
      if (o.offBpm >= o.onBpm) o.offBpm = o.onBpm - 1;
      o.dwellSec = constrain((int)(j["dwellSec"] | 5), 0, 120);
      o.noSignal = constrain((int)(j["noSignal"] | 2), 0, 2);
      c.outputs[c.nOutputs++] = o;
    }
  }
}

bool configLoad(Config& c) {
  configDefaults(c);
  File f = LittleFS.open("/config.json", "r");
  if (!f) return false;
  JsonDocument d;
  DeserializationError e = deserializeJson(d, f);
  f.close();
  if (e) return false;
  configFromJson(c, d.as<JsonVariantConst>());
  return true;
}

bool configSave(const Config& c) {
  JsonDocument d;
  configToJson(c, d, false);
  File f = LittleFS.open("/config.json.tmp", "w");
  if (!f) return false;
  size_t expected = measureJson(d);
  size_t written = serializeJson(d, f);
  f.flush();
  bool ok = written > 0 && written == expected && !f.getWriteError();
  f.close();
  if (!ok) { LittleFS.remove("/config.json.tmp"); return false; }
  if (!LittleFS.rename("/config.json.tmp", "/config.json")) {
    LittleFS.remove("/config.json.tmp");
    return false;
  }
  return true;
}
