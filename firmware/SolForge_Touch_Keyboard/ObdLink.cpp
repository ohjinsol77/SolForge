#include <Arduino.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include "ObdLink.h"

namespace obd {
std::atomic<State> state{Idle};
std::atomic<int> choice{-1};
std::atomic<uint32_t> selected{0};
std::atomic<int> values[count];
std::atomic<uint32_t> timestamps[count];
char devices[4][36];
unsigned deviceCount;
uint32_t supported;
bool monjaroFallback;
static std::atomic<bool> cancel{false}, running{false};
bool busy(){ return running.load(); }
uint8_t displayOrder[6];
static NimBLEClient *client;
static NimBLERemoteCharacteristic *tx;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static char reply[384];
static size_t used;
static bool done, overflow;

static void receive(NimBLERemoteCharacteristic*, uint8_t *data, size_t len, bool) {
  portENTER_CRITICAL(&lock);
  for (size_t i=0; i<len && !done; ++i) {
    if (data[i] == '>') done = true;
    else if (used < sizeof(reply)-1) reply[used++] = data[i];
    else overflow = true;
  }
  portEXIT_CRITICAL(&lock);
}

static bool command(const char *cmd, uint32_t timeout) {
  if (cancel || !client->isConnected()) return false;
  portENTER_CRITICAL(&lock);
  used = 0;
  done = overflow = false;
  portEXIT_CRITICAL(&lock);
  if (!tx->writeValue(cmd, strlen(cmd), !tx->canWriteNoResponse())) return false;
  uint32_t startMs = millis();
  while (!cancel && client->isConnected() && millis()-startMs < timeout) {
    portENTER_CRITICAL(&lock);
    bool ready = done;
    if (ready) reply[used] = 0;
    portEXIT_CRITICAL(&lock);
    if (ready) return !overflow;
    delay(10);
  }
  return false; // Never send a second query while a reply may still be in flight.
}

static bool openSerial() {
  for (auto service : client->getServices(true)) {
    auto uuid = service->getUUID();
    if (!(uuid == NimBLEUUID(uint16_t(0xfff0)) || uuid == NimBLEUUID(uint16_t(0xffe0)) ||
          uuid == NimBLEUUID(uint16_t(0x18f0)) ||
          uuid == NimBLEUUID("6e400001-b5a3-f393-e0a9-e50e24dcca9e"))) continue;
    NimBLERemoteCharacteristic *rx = nullptr;
    tx = nullptr;
    for (auto ch : service->getCharacteristics(true)) {
      if (ch->canNotify() || ch->canIndicate()) rx = ch;
      if (ch->canWrite() || ch->canWriteNoResponse()) {
        if (!tx || ch->getUUID() == NimBLEUUID(uint16_t(0xfff2)) ||
            ch->getUUID() == NimBLEUUID(uint16_t(0xffe2))) tx = ch;
      }
    }
    if (rx && tx && rx->subscribe(rx->canNotify(), receive, true)) return true;
  }
  return false;
}

static State session() {
  auto scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setMaxResults(48);
  auto results = scan->getResults(4500);
  const NimBLEAdvertisedDevice *matches[4];
  deviceCount = 0;
  for (int i=0; i<results.getCount() && deviceCount<4; ++i) {
    auto d = results.getDevice(i);
    if (!d->isConnectable()) continue;
    auto name = d->getName();
    for (char &c : name) c = toupper((unsigned char)c);
    if (name.find("KONNWEI")==std::string::npos && name.find("OBD")==std::string::npos &&
        name.find("ELM")==std::string::npos && name.find("KW901")==std::string::npos) continue;
    auto addr = d->getAddress().toString();
    snprintf(devices[deviceCount],36,"%.16s  %s",name.c_str(),addr.c_str());
    matches[deviceCount++] = d;
  }
  if (!deviceCount) return NotFound;
  Preferences prefs;
  prefs.begin("gk",false);
  memset(displayOrder,255,6);
  if(prefs.getBytesLength("obdOrder")==6) prefs.getBytes("obdOrder",displayOrder,6);
  if(prefs.getBool("obdAuto",false)) {
    String peer=prefs.getString("obdPeer","");
    for(unsigned i=0;i<deviceCount;++i)
      if(peer==matches[i]->getAddress().toString().c_str()) choice=i;
  }
  prefs.end();
  state = Choose;
  while (!cancel && choice < 0) delay(40);
  if (cancel || unsigned(choice.load())>=deviceCount) return Idle;
  state = Linking;
  client = NimBLEDevice::createClient();
  if (!client) return LinkError;
  client->setConnectTimeout(6000);
  if (!client->connect(matches[choice.load()]) || cancel || !openSerial()) return LinkError;
  String peer=matches[choice.load()]->getAddress().toString().c_str();
  scan->clearResults();
  if (!command("ATZ\r",4000)) return LinkError;
  for (auto cmd : {"ATE0\r","ATL0\r","ATS0\r","ATH0\r","ATSP0\r"})
    if (!command(cmd,2000) || !strstr(reply,"OK")) return LinkError;
  state = Probe;
  supported = 0;
  char cmd[8];
  for (unsigned base=0; base<=0x40; base+=32) {
    snprintf(cmd,sizeof(cmd),"01%02X\r",base);
    uint32_t bits;
    if (!command(cmd,base ? 3500 : 15000)) return NoData;
    if (!parse(reply,base,4,bits)) break;
    supported |= supportedBy(base,bits);
    if (!(bits & 1)) break;
  }
  // Some adapters return a prompt but omit the capability bitmap. Try only
  // independently decodable standard engine PIDs in the Monjaro fallback.
  monjaroFallback = !supported;
  if (monjaroFallback) {
    for (unsigned i=0; i<count; ++i) {
      if (!monjaroCandidate(items[i].pid)) continue;
      snprintf(cmd,sizeof(cmd),"01%02X\r",unsigned(items[i].pid));
      uint32_t raw;
      if (!command(cmd,3500)) return NoData;
      if (parse(reply,items[i].pid,items[i].bytes,raw)) supported |= 1UL<<i;
      delay(120);
    }
  }
  if (!supported) return NoData;
  selected = selection(supported, selected.load());
  prefs.begin("gk",false);
  if(prefs.getUInt("obdKnown",0)!=supported) prefs.putUInt("obdKnown",supported);
  if(prefs.getString("obdPeer","")!=peer) prefs.putString("obdPeer",peer);
  prefs.end();
  state = Live;
  int misses = 0;
  for (unsigned i=0; !cancel; i=(i+1)%count) {
    if (!(selected.load() & (1UL<<i))) continue;
    snprintf(cmd,sizeof(cmd),"01%02X\r",unsigned(items[i].pid));
    if (!command(cmd,2200)) return LinkError;
    uint32_t raw;
    if (parse(reply,items[i].pid,items[i].bytes,raw)) {
      values[i] = raw;
      timestamps[i] = millis();
      misses = 0;
    } else {
      values[i] = -1;
      if (++misses >= 12) return NoData;
    }
    delay(120);
  }
  return Idle;
}

static void worker(void *) {
  State result = LowMemory;
  if (NimBLEDevice::init("")) {
    client = nullptr;
    result = session();
    if (client && client->isConnected()) {
      client->disconnect();
      for (int i=0; i<100 && client->isConnected(); ++i) delay(20);
    }
    NimBLEDevice::deinit(true);
  }
  state = cancel ? Idle : result;
  running = false;
  vTaskDelete(nullptr);
}

void start(uint32_t saved) {
  if (running.exchange(true)) return;
  choice = -1;
  cancel = false;
  selected = saved;
  for (auto &v : values) v = -1;
  state = Scanning;
  if (!psramFound() || ESP.getFreeHeap()<95000 ||
      xTaskCreate(worker,"obd",8192,nullptr,1,nullptr)!=pdPASS) {
    state = LowMemory;
    running = false;
  }
}
void stop() {
  cancel = true;
  state = running ? Closing : Idle;
}
}
