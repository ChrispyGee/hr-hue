#include "hrsource.h"

static bool usable(const HrSample& s, uint32_t timeoutMs) {
  return s.valid && s.bpm > 0 && s.ageMs < timeoutMs;
}

HrPick pickHr(uint8_t mode, const HrSample& ble, const HrSample& net, uint32_t timeoutMs) {
  HrPick p;
  if (mode != HR_NET && usable(ble, timeoutMs)) {
    p.signal = true; p.bpm = ble.bpm; p.source = HRS_BLE;
  } else if (mode != HR_BLE && usable(net, timeoutMs)) {
    p.signal = true; p.bpm = net.bpm; p.source = HRS_NET;
  }
  return p;
}
