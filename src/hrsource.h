#pragma once
#include <stdint.h>

// Chooses which heart-rate input drives the lights. Pure logic (host-testable).
enum HrMode : uint8_t { HR_AUTO = 0, HR_BLE = 1, HR_NET = 2 };
enum HrSourceId : uint8_t { HRS_NONE = 0, HRS_BLE, HRS_NET };

struct HrSample {
  bool valid = false;        // has ever produced a reading
  int bpm = 0;
  uint32_t ageMs = 0;        // time since the last reading
};

struct HrPick {
  bool signal = false;
  int bpm = 0;
  uint8_t source = HRS_NONE;
};

// A sample is usable when valid, bpm > 0 and fresher than timeoutMs.
// AUTO prefers Bluetooth and falls back to the network (ANT+ bridge) feed.
HrPick pickHr(uint8_t mode, const HrSample& ble, const HrSample& net, uint32_t timeoutMs);
