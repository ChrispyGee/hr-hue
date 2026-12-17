#pragma once
#include <Arduino.h>
#include <vector>

struct SeenDevice {
  String name;
  String addr;
  int rssi;
};

void hrBleBegin();  // creates the task and mutex; scanning waits for hrBleStartScanning()
void hrBlePause(bool pause);  // stop scanning/disconnect (used during firmware updates to free the radio)
void hrBleStartScanning();  // call once Wi-Fi has settled
void hrBleSetFilter(const String& addr, const String& name);
void hrBleRescan();  // drop the current connection and scan again
bool hrBleConnected();
int hrBleBpm();
uint32_t hrBleLastMs();
String hrBleDeviceName();
std::vector<SeenDevice> hrBleSeen();
