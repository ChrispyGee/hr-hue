#pragma once
#include <Arduino.h>
#include <vector>

struct SeenDevice {
  String name;
  String addr;
  int rssi;
};

void hrBleBegin();
void hrBleSetFilter(const String& addr, const String& name);
void hrBleSetEnabled(bool on);  // false: disconnect and stop scanning
void hrBleRescan();  // drop the current connection and scan again
bool hrBleConnected();
int hrBleBpm();
uint32_t hrBleLastMs();
String hrBleDeviceName();
std::vector<SeenDevice> hrBleSeen();
