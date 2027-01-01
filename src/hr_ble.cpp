#include "hr_ble.h"
#include <NimBLEDevice.h>

static const NimBLEUUID kHrService((uint16_t)0x180D);
static const NimBLEUUID kHrChar((uint16_t)0x2A37);

static SemaphoreHandle_t g_mu;
static String g_fAddr, g_fName;
static volatile bool g_connected = false;
static volatile int g_bpm = 0;
static volatile uint32_t g_lastMs = 0;
static String g_devName;
static std::vector<SeenDevice> g_seen;
static NimBLEClient* g_client = nullptr;
static volatile bool g_rescan = false;
static volatile bool g_go = false;
static volatile bool g_pause = false;

class ClientCb : public NimBLEClientCallbacks {
  void onConnect(NimBLEClient*) override { Serial.println("ble: link up"); }
  void onDisconnect(NimBLEClient*, int reason) override {
    g_connected = false;
    g_bpm = 0;
    g_lastMs = 0;
    Serial.printf("ble: disconnected (reason %d)\n", reason);
  }
};
static ClientCb g_clientCb;

static void onNotify(NimBLERemoteCharacteristic*, uint8_t* d, size_t len, bool) {
  if (len < 2) return;
  int bpm = (d[0] & 1) ? (len >= 3 ? d[1] | (d[2] << 8) : 0) : d[1];
  if (bpm <= 0 || bpm > 250) return;  // 0 = no contact / invalid
  g_bpm = bpm;
  g_lastMs = millis();
}

static bool matches(NimBLEAdvertisedDevice& dev, const String& fAddr, const String& fName) {
  String addr = String(dev.getAddress().toString().c_str());
  String name = String(dev.getName().c_str());
  if (fAddr.length()) return addr.equalsIgnoreCase(fAddr);
  if (fName.length()) return name.indexOf(fName) >= 0;
  return true;  // first heart-rate device seen
}

static bool connectTo(NimBLEAdvertisedDevice& dev) {
  if (!g_client) {
    g_client = NimBLEDevice::createClient();
    g_client->setClientCallbacks(&g_clientCb, false);
    g_client->setConnectTimeout(8000);
  }
  Serial.printf("ble: connecting to %s (%s)\n", dev.getName().c_str(), dev.getAddress().toString().c_str());
  if (!g_client->connect(&dev)) {
    Serial.printf("ble: connect failed (error %d)\n", g_client->getLastError());
    return false;
  }
  NimBLERemoteService* svc = g_client->getService(kHrService);
  if (!svc) { Serial.println("ble: heart rate service 0x180D not found"); g_client->disconnect(); return false; }
  NimBLERemoteCharacteristic* ch = svc->getCharacteristic(kHrChar);
  if (!ch) { Serial.println("ble: characteristic 0x2A37 not found"); g_client->disconnect(); return false; }
  if (!ch->canNotify()) { Serial.println("ble: 0x2A37 cannot notify"); g_client->disconnect(); return false; }
  if (!ch->subscribe(true, onNotify)) { Serial.println("ble: subscribe failed"); g_client->disconnect(); return false; }
  String name = String(dev.getName().c_str());
  xSemaphoreTake(g_mu, portMAX_DELAY);
  g_devName = name;
  xSemaphoreGive(g_mu);
  g_connected = true;
  Serial.printf("ble: connected to %s (%s)\n", name.c_str(), dev.getAddress().toString().c_str());
  return true;
}

static void bleTask(void*) {
  while (!g_go) vTaskDelay(pdMS_TO_TICKS(100));  // keep the radio free while Wi-Fi associates
  NimBLEDevice::init("hr-hue");
  Serial.println("ble: started, scanning for heart-rate devices");
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(80);

  for (;;) {
    if (g_rescan) {
      g_rescan = false;
      if (g_client && g_client->isConnected()) g_client->disconnect();
      g_connected = false;
      g_bpm = 0;
      g_lastMs = 0;
    }
    if (g_pause) {
      if (g_client && g_client->isConnected()) g_client->disconnect();
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    if (g_connected) { vTaskDelay(pdMS_TO_TICKS(500)); continue; }

    NimBLEScanResults res = scan->getResults(6000, false);  // blocks for 6 s (v2 API: ms)
    String fAddr, fName;
    xSemaphoreTake(g_mu, portMAX_DELAY);
    fAddr = g_fAddr; fName = g_fName;
    g_seen.clear();
    xSemaphoreGive(g_mu);

    NimBLEAdvertisedDevice* pick = nullptr;
    std::vector<SeenDevice> seen;
    Serial.printf("ble: scan done, %d devices, filter addr='%s' name='%s'\n", (int)res.getCount(), fAddr.c_str(), fName.c_str());
    for (int i = 0; i < res.getCount(); i++) {
      NimBLEAdvertisedDevice dev = *res.getDevice(i);
      bool hr = dev.isAdvertisingService(kHrService);
      // Log HR devices and any named device (Garmin may advertise HR only while broadcasting).
      if (hr || dev.haveName())
        Serial.printf("ble:   %s %s rssi %d%s\n", dev.getAddress().toString().c_str(), dev.getName().c_str(), dev.getRSSI(), hr ? " [HR]" : "");
      if (!hr) continue;
      seen.push_back({String(dev.getName().c_str()), String(dev.getAddress().toString().c_str()), dev.getRSSI()});
      if (!pick && matches(dev, fAddr, fName)) pick = new NimBLEAdvertisedDevice(dev);
    }
    xSemaphoreTake(g_mu, portMAX_DELAY);
    g_seen = seen;
    xSemaphoreGive(g_mu);

    if (pick) {
      if (!connectTo(*pick)) Serial.println("ble: connect failed");
      delete pick;
    }
    scan->clearResults();
    vTaskDelay(pdMS_TO_TICKS(g_connected ? 100 : 1500));
  }
}

void hrBleStartScanning() { g_go = true; }

void hrBlePause(bool pause) {
  g_pause = pause;
  if (pause) {
    NimBLEScan* scan = NimBLEDevice::getScan();
    if (scan && scan->isScanning()) scan->stop();
  }
}

void hrBleBegin() {
  g_mu = xSemaphoreCreateMutex();
  xTaskCreate(bleTask, "ble", 8192, nullptr, 1, nullptr);
}

void hrBleSetFilter(const String& addr, const String& name) {
  xSemaphoreTake(g_mu, portMAX_DELAY);
  g_fAddr = addr; g_fName = name;
  xSemaphoreGive(g_mu);
}

void hrBleRescan() { g_rescan = true; }
bool hrBleConnected() { return g_connected; }
int hrBleBpm() { return g_bpm; }
uint32_t hrBleLastMs() { return g_lastMs; }
String hrBleDeviceName() {
  xSemaphoreTake(g_mu, portMAX_DELAY);
  String name = g_devName;
  xSemaphoreGive(g_mu);
  return name;
}

std::vector<SeenDevice> hrBleSeen() {
  xSemaphoreTake(g_mu, portMAX_DELAY);
  auto v = g_seen;
  xSemaphoreGive(g_mu);
  return v;
}
