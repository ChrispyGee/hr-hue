#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

constexpr int kMaxOutputs = 6;

struct Palette {
  uint8_t n = 1;                 // number of colours (1..5)
  uint32_t rgb[5] = {0xffffff};  // 0xRRGGBB
  uint8_t bri = 50;              // 0..100, 0 = off
  uint8_t pattern = 0;           // Pattern enum (gradient lights only)
};

enum OutMode : uint8_t {
  OUT_GRADIENT = 0,    // gradient strip: palette + pattern along its length
  OUT_COLOUR,          // any colour bulb: one colour from the palette
  OUT_BRIGHTNESS,      // dimmable bulb: brightness only
  OUT_ONOFF,           // plug or any light: on/off by BPM threshold
};

// One Hue light and how heart rate drives it.
struct Output {
  String id, name;
  uint8_t mode = OUT_GRADIENT;
  uint8_t points = 5;       // gradient: points to send (2..5)
  uint8_t pick = 0;         // colour: 0 first, 1 middle, 2 last palette colour
  uint8_t briFollow = 0;    // brightness: 0 = zone brightness, 1 = follow BPM
  uint8_t minBri = 10, maxBri = 100;
  int minBpm = 90, maxBpm = 170;
  int onBpm = 150, offBpm = 140, dwellSec = 5;  // on/off
  uint8_t noSignal = 2;     // on/off: 0 leave, 1 on, 2 off
};

struct Config {
  String wifiSsid, wifiPass, uiPass;
  String hueIp, hueKey;
  uint16_t transitionMs = 1000;
  String watchAddr, watchName;
  int maxHr = 190;
  float pct[5] = {50, 60, 70, 80, 90};
  int hyst = 3, dwellSec = 4, timeoutSec = 10;
  uint8_t hrSource = 0;  // HrMode: 0 auto (BLE then network), 1 BLE only, 2 network only
  Palette zones[6];   // 0 = rest, 1..5 = zones
  Palette noSignal;
  Output outputs[kMaxOutputs];
  uint8_t nOutputs = 0;
};

extern Config g_cfg;

void configDefaults(Config& c);
bool configLoad(Config& c);
bool configSave(const Config& c);
// forUi: secrets (wifi/ui password, Hue key) are replaced by "...Set" booleans.
void configToJson(const Config& c, JsonDocument& d, bool forUi);
// Merge: absent fields keep their value; empty secrets keep the stored secret.
void configFromJson(Config& c, JsonVariantConst d);
