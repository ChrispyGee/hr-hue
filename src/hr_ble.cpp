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
static volatile bool g_enabled = true;

class ClientCb : public NimBLEClientCallbacks {
  void onConnect(NimBLEClient*) override {}
  void onDisconnect(NimBLEClient*, int reason) override {
    g_connected = false;
    Serial.println("ble: disconnected");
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
  if (!g_client->connect(&dev)) return false;
  NimBLERemoteService* svc = g_client->getService(kHrService);
  NimBLERemoteCharacteristic* ch = svc ? svc->getCharacteristic(kHrChar) : nullptr;
  if (!ch || !ch->canNotify() || !ch->subscribe(true, onNotify)) {
    g_client->disconnect();
    return false;
  }
  g_devName = String(dev.getName().c_str());
  g_connected = true;
  Serial.printf("ble: connected to %s (%s)\n", g_devName.c_str(), dev.getAddress().toString().c_str());
  return true;
}

static void bleTask(void*) {
  NimBLEDevice::init("hr-hue");
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(80);

  for (;;) {
    if (g_rescan) {
      g_rescan = false;
      if (g_client && g_client->isConnected()) g_client->disconnect();
      g_connected = false;
    }
    if (!g_enabled) {
      if (g_client && g_client->isConnected()) g_client->disconnect();
      g_connected = false;
      vTaskDelay(pdMS_TO_TICKS(1000));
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
    for (int i = 0; i < res.getCount(); i++) {
      NimBLEAdvertisedDevice dev = *res.getDevice(i);
      if (!dev.isAdvertisingService(kHrService)) continue;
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
void hrBleSetEnabled(bool on) { g_enabled = on; }
bool hrBleConnected() { return g_connected; }
int hrBleBpm() { return g_bpm; }
uint32_t hrBleLastMs() { return g_lastMs; }
String hrBleDeviceName() { return g_devName; }

std::vector<SeenDevice> hrBleSeen() {
  xSemaphoreTake(g_mu, portMAX_DELAY);
  auto v = g_seen;
  xSemaphoreGive(g_mu);
  return v;
}
