#pragma once
#include <stdint.h>

// Status colour for the board's RGB LED. Pure logic (no Arduino calls) so it can be unit-tested on the host.
//
//   Red                no Wi-Fi
//   Pulsing amber      Wi-Fi up, searching for the bridge, no heart-rate source
//   Solid amber        bridge OK, no heart-rate source
//   Pulsing blue       heart-rate source connected, searching for the bridge
//   Blue               heart-rate source and bridge OK. Rest is solid; zone N shows N quick off-flashes
//                      in a pattern that repeats every kLedZoneCycleMs, whatever the zone.
struct LedInputs {
  bool wifiUp = false;
  bool bridgeOk = false;
  bool bleConnected = false;
  bool signal = false;  // heart-rate data is arriving (zone is only meaningful then)
  int zone = 0;         // 0 = rest, 1..5
};

struct LedRgb {
  uint8_t r = 0, g = 0, b = 0;
  bool operator==(const LedRgb& o) const { return r == o.r && g == o.g && b == o.b; }
};

constexpr uint32_t kLedPulseMs = 2000;       // one slow pulse, dim to bright and back
constexpr uint32_t kLedZoneCycleMs = 3000;   // the zone pattern repeats at this interval for every zone
constexpr uint32_t kLedFlashStepMs = 300;    // each flash takes this long: on for the first half, off for the second
constexpr int kLedLevels = 4;                // 0 off, 1 dim, 2 normal, 3 bright

// level selects overall brightness (0..3). ms is any free-running millisecond clock.
LedRgb ledColour(const LedInputs& in, uint32_t ms, int level);
