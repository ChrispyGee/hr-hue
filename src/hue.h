#pragma once
#include <Arduino.h>

constexpr int kHueMaxCmds = 6;

enum HueKind : uint8_t { HK_NONE = 0, HK_GRADIENT, HK_COLOUR, HK_BRIGHTNESS, HK_ONOFF };

// What one light should currently be doing.
struct HueCmd {
  char id[40] = {0};
  uint8_t kind = HK_NONE;  // HK_NONE = leave this light alone
  uint8_t n = 0;           // gradient points (colour uses rgb[0])
  uint32_t rgb[5] = {0};
  uint8_t bri = 0;         // 0..100, 0 = off
  bool on = false;         // HK_ONOFF
};

struct HueTarget {
  HueCmd cmd[kHueMaxCmds];
  uint8_t count = 0;
};

struct HueStatus {
  bool configured = false;
  bool ok = false;
  String lastError;
  uint32_t lastSendMs = 0;
};

void hueBegin();
void hueConfigure(const String& ip, const String& key, uint16_t transitionMs);
void hueSetTarget(const HueTarget& t);
HueStatus hueStatus();

// Blocking helpers used by the web UI.
bool huePair(const String& ip, String& keyOut, String& err);
bool hueListLights(const String& ip, const String& key, String& jsonOut, String& err);
bool hueDiscover(String& ipOut);
