#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WiFi.h>
#include "app.h"
#include "config.h"
#include "hr_ble.h"
#include "hue.h"
#include "patterns.h"
#include "web.h"
#include "zones.h"
#include "demo.h"
#include "statusled.h"

Live g_live;
static ZoneTracker zoneTracker;
static ZoneParams zoneParams;
static DemoPlan demoPlan;
static uint32_t demoStartMs = 0;
static PlugTracker onoff[kMaxOutputs];
static bool g_otaStarted = false;

void applyConfig() {
  ZoneParams& p = zoneParams;
  p.maxHr = g_cfg.maxHr;
  for (int i = 0; i < 5; i++) p.pct[i] = g_cfg.pct[i];
  p.hystBpm = g_cfg.hyst;
  p.dwellMs = g_cfg.dwellSec * 1000UL;
  zoneTracker.configure(p);
  for (int i = 0; i < g_cfg.nOutputs; i++) {
    const Output& o = g_cfg.outputs[i];
    onoff[i].configure(o.onBpm, o.offBpm, o.dwellSec * 1000UL);
  }
  hrBleSetFilter(g_cfg.watchAddr, g_cfg.watchName);
  hueConfigure(g_cfg.hueIp, g_cfg.hueKey, g_cfg.transitionMs);
  if (g_otaStarted && g_cfg.uiPass.length()) ArduinoOTA.setPassword(g_cfg.uiPass.c_str());
}

static bool g_wifiUp = false;

// The board's addressable RGB LED (GPIO 48 on the standard DevKitC-1; some boards use another pin).
#ifndef STATUS_LED_PIN
#define STATUS_LED_PIN 48
#endif

// Drive the status LED from the live state. Only writes when the colour changes.
static void statusLedUpdate(uint32_t now) {
  static uint32_t last = 0;
  static LedRgb shown;
  static bool first = true;
  if (!first && now - last < 30) return;
  last = now;
  LedInputs in;
  in.wifiUp = WiFi.status() == WL_CONNECTED;
  in.bridgeOk = hueStatus().ok;
  in.bleConnected = hrBleConnected();
  in.signal = g_live.signal;
  in.zone = g_live.zone;
  LedRgb c = ledColour(in, now, g_cfg.ledLevel);
  if (first || !(c == shown)) {
    rgbLedWrite(STATUS_LED_PIN, c.r, c.g, c.b);
    shown = c;
    first = false;
  }
}

static void onWifiUp() {
  g_wifiUp = true;
  Serial.printf("wifi: connected, http://%s/\n", WiFi.localIP().toString().c_str());
  MDNS.begin("hr-hue");
  MDNS.addService("http", "tcp", 80);
  if (!g_otaStarted) {  // network upload for `pio run -e ota -t upload`; same password as the web UI
    g_otaStarted = true;
    ArduinoOTA.setHostname("hr-hue");
    if (g_cfg.uiPass.length()) ArduinoOTA.setPassword(g_cfg.uiPass.c_str());
    ArduinoOTA.setMdnsEnabled(false);  // mDNS is already running
    ArduinoOTA.begin();
  }
}

static void startWifi() {
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    Serial.printf("wifi: disconnected, reason %d\n", info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.setHostname("hr-hue");
  WiFi.setAutoReconnect(true);
  if (g_cfg.wifiSsid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(g_cfg.wifiSsid.c_str(), g_cfg.wifiPass.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 30000) delay(250);
  }
  if (WiFi.status() == WL_CONNECTED) {
    onWifiUp();
  } else {
    // Setup mode: open AP so the UI can be reached to enter Wi-Fi details.
    // The station keeps trying in the background (it is already connecting; do not call begin() again).
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP("HR-Hue-Setup");
    Serial.printf("wifi: setup AP 'HR-Hue-Setup', http://%s/\n", WiFi.softAPIP().toString().c_str());
  }
}

// Called from loop(): if the station joins after the setup AP was started, finish bringing it up.
static void wifiPoll() {
  static uint32_t last = 0;
  if (millis() - last < 2000) return;
  last = millis();
  if (!g_wifiUp && WiFi.status() == WL_CONNECTED) {
    onWifiUp();
    if (WiFi.softAPgetStationNum() == 0) WiFi.mode(WIFI_STA);  // drop the setup AP once nobody is using it
  } else if (g_wifiUp && WiFi.status() != WL_CONNECTED) {
    g_wifiUp = false;  // lost the link; auto-reconnect will bring it back and we re-announce
    Serial.println("wifi: link lost, reconnecting");
  }
}

// Work out what one light should do for the given palette.
static void paletteCmd(const Output& o, const Palette& p, int bpm, bool follow, HueCmd& c) {
  c.bri = p.bri;
  switch (o.mode) {
    case OUT_GRADIENT:
      c.kind = HK_GRADIENT;
      c.n = o.points;
      buildPattern(p.pattern, p.rgb, p.n, o.points, 0.0f, c.rgb);  // level patterns are rebuilt by the caller
      break;
    case OUT_COLOUR: {
      c.kind = HK_COLOUR;
      c.n = 1;
      int idx = o.pick == 0 ? 0 : o.pick == 1 ? p.n / 2 : p.n - 1;
      c.rgb[0] = p.rgb[idx];
      break;
    }
    case OUT_BRIGHTNESS:
      c.kind = HK_BRIGHTNESS;
      if (follow && o.briFollow) {
        float f = constrain((float)(bpm - o.minBpm) / (o.maxBpm - o.minBpm), 0.0f, 1.0f);
        c.bri = (uint8_t)(o.minBri + f * (o.maxBri - o.minBri) + 0.5f);
      }
      break;
    default: break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  if (!LittleFS.begin(true)) Serial.println("LittleFS mount failed");
  configLoad(g_cfg);
  // Create the BLE/Hue tasks (and their mutexes) before applyConfig() uses them.
  hrBleBegin();
  hueBegin();
  applyConfig();
  statusLedUpdate(millis());  // red until Wi-Fi is up
  startWifi();
  hrBleStartScanning();
  webBegin();
}

void loop() {
  webLoop();
  wifiPoll();
  if (g_wifiUp) ArduinoOTA.handle();
  statusLedUpdate(millis());

  static uint32_t lastTick = 0;
  uint32_t now = millis();
  if (now - lastTick < 200) { delay(5); return; }
  lastTick = now;

  // Demo sweep: start or stop on request, then override the heart rate while it runs.
  if (g_live.demoCmd == 1) {
    // Hold long enough for every dwell timer to commit, so each zone and each plug change shows.
    uint32_t dwell = zoneParams.dwellMs;
    for (int i = 0; i < g_cfg.nOutputs; i++)
      if (g_cfg.outputs[i].mode == OUT_ONOFF && g_cfg.outputs[i].dwellSec * 1000UL > dwell) dwell = g_cfg.outputs[i].dwellSec * 1000UL;
    uint32_t hold = (uint32_t)constrain((int)g_live.demoHoldSec, 3, 60) * 1000UL;
    if (hold < dwell + 2000) hold = dwell + 2000;
    demoBuild(zoneParams, hold, 3000, demoPlan);
    demoStartMs = now;
    g_live.demoSteps = demoPlan.n;
    g_live.demoTotalMs = demoDurationMs(demoPlan);
    g_live.demoOn = true;
    g_live.testUntil = 0;
    zoneTracker.reset();
    for (auto& t : onoff) t.reset(false);
  } else if (g_live.demoCmd == 2 && g_live.demoOn) {
    g_live.demoOn = false;
    zoneTracker.reset();
    for (auto& t : onoff) t.reset(false);
  }
  g_live.demoCmd = 0;
  int demoBpm = 0, demoStep = 0;
  if (g_live.demoOn) {
    if (demoAt(demoPlan, now - demoStartMs, demoBpm, demoStep)) {
      g_live.demoStep = demoStep;
      g_live.demoElapsedMs = now - demoStartMs;
    } else {
      g_live.demoOn = false;  // finished: hand back to the real heart rate
    }
  }

  int bpm;
  bool signal;
  if (g_live.demoOn) {
    bpm = demoBpm;
    signal = true;
  } else if (g_live.simEnabled) {
    bpm = g_live.simBpm;
    signal = true;
  } else {
    bpm = hrBleBpm();
    signal = hrBleConnected() && (uint32_t)(now - hrBleLastMs()) < g_cfg.timeoutSec * 1000UL && bpm > 0;
  }
  g_live.bpm = signal ? bpm : 0;
  g_live.signal = signal;

  static bool wasSignal = false;
  bool testing = g_live.testUntil && (int32_t)(now - g_live.testUntil) < 0;
  if (!testing) g_live.testUntil = 0;

  // Pick the palette and zone progress driving the colour-based outputs.
  const Palette* pal;
  float level = 1.0f;
  bool follow = false;  // brightness outputs may follow BPM
  if (testing) {
    int z = g_live.testZone;
    pal = (z >= 0 && z < kZoneCount) ? &g_cfg.zones[z] : &g_cfg.noSignal;
    level = 0.7f;
  } else if (signal) {
    if (!wasSignal) { zoneTracker.reset(); for (auto& t : onoff) t.reset(false); }
    int z = zoneTracker.update(bpm, now);
    g_live.zone = z;
    pal = &g_cfg.zones[z];
    level = zoneTracker.level(z, bpm);
    follow = true;
  } else {
    zoneTracker.reset();
    for (auto& t : onoff) t.reset(false);
    g_live.zone = 0;
    pal = &g_cfg.noSignal;
  }
  wasSignal = signal && !testing;

  HueTarget target;
  for (int i = 0; i < g_cfg.nOutputs; i++) {
    const Output& o = g_cfg.outputs[i];
    HueCmd& c = target.cmd[target.count++];
    strlcpy(c.id, o.id.c_str(), sizeof c.id);
    g_live.outOn[i] = -1;
    if (o.mode == OUT_ONOFF) {
      if (testing && g_live.testPlug >= 0) {
        c.kind = HK_ONOFF; c.on = g_live.testPlug == 1;
      } else if (testing) {
        c.kind = HK_NONE;
      } else if (signal) {
        c.kind = HK_ONOFF; c.on = onoff[i].update(bpm, now);
      } else if (o.noSignal != 0) {
        c.kind = HK_ONOFF; c.on = o.noSignal == 1;
      } else {
        c.kind = HK_NONE;  // leave as is
      }
      if (c.kind == HK_ONOFF) g_live.outOn[i] = c.on ? 1 : 0;
      continue;
    }
    paletteCmd(o, *pal, bpm, follow, c);
    if (o.mode == OUT_GRADIENT && pal->pattern == PAT_LEVEL)
      buildPattern(pal->pattern, pal->rgb, pal->n, o.points, level, c.rgb);
  }
  hueSetTarget(target);
}
