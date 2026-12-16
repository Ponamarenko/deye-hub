#include "RuntimeStats.h"

namespace RuntimeStats {

namespace {

portMUX_TYPE statsMux = portMUX_INITIALIZER_UNLOCKED;

bool transportConnected = false;
char transportName[32] = "";
char transportError[64] = "";
uint32_t transportSn = 0;
uint32_t cycleMs = 0;
uint32_t cycleCount = 0;
uint32_t failCount = 0;
uint32_t lastCycleMs = 0;
bool lastOk = false;
bool lastPartial = false;
uint8_t blocksOk = 0;
uint8_t blocksTotal = 0;
char lastError[64] = "";
bool discoveryFound = false;
char discoveryIp[20] = "";
uint32_t discoverySn = 0;
char discoveryError[48] = "";
uint32_t ingestSent = 0;
uint32_t ingestFailed = 0;
uint16_t ingestSpool = 0;
char ingestError[48] = "";
char otaState[24] = "";
char rebootReason[48] = "";
// Wi-Fi metrics
uint32_t wifiReconnects = 0;
char wifiLastDisconnectReason[32] = "";
constexpr uint16_t LOG_RING_SIZE = 256;
char logRing[LOG_RING_SIZE][128];
uint16_t logHead = 0, logCount = 0;

void copyStr(char* dst, size_t size, const char* src) {
  if (!src) src = "";
  strncpy(dst, src, size - 1);
  dst[size - 1] = '\0';
}

}  // namespace

void setTransport(bool connected, const char* name, const char* error) {
  portENTER_CRITICAL(&statsMux);
  transportConnected = connected;
  copyStr(transportName, sizeof(transportName), name);
  copyStr(transportError, sizeof(transportError), error);
  portEXIT_CRITICAL(&statsMux);
}

void noteCycle(uint32_t elapsedMs, bool ok, uint8_t okBlocks, uint8_t totalBlocks,
               bool partial, const char* error) {
  portENTER_CRITICAL(&statsMux);
  lastCycleMs = elapsedMs;
  if (elapsedMs > cycleMs) cycleMs = elapsedMs;
  cycleCount++;
  lastOk = ok;
  lastPartial = partial;
  blocksOk = okBlocks;
  blocksTotal = totalBlocks;
  if (!ok) failCount++;
  copyStr(lastError, sizeof(lastError), error);
  portEXIT_CRITICAL(&statsMux);
}

void noteTransportSerial(uint32_t sn) {
  portENTER_CRITICAL(&statsMux);
  transportSn = sn;
  portEXIT_CRITICAL(&statsMux);
}

void noteDiscovery(bool found, const String& ip, uint32_t sn, const String& error) {
  portENTER_CRITICAL(&statsMux);
  discoveryFound = found;
  copyStr(discoveryIp, sizeof(discoveryIp), ip.c_str());
  discoverySn = sn;
  copyStr(discoveryError, sizeof(discoveryError), error.c_str());
  portEXIT_CRITICAL(&statsMux);
}

void noteIngest(uint32_t sent, uint32_t failed, uint16_t spool, const char* error) {
  portENTER_CRITICAL(&statsMux);
  ingestSent = sent;
  ingestFailed = failed;
  ingestSpool = spool;
  copyStr(ingestError, sizeof(ingestError), error);
  portEXIT_CRITICAL(&statsMux);
}

void noteWake(bool fromDeepSleep) {
  portENTER_CRITICAL(&statsMux);
  copyStr(rebootReason, sizeof(rebootReason), fromDeepSleep ? "deep_sleep" : "power_on");
  portEXIT_CRITICAL(&statsMux);
}

void noteOtaState(const char* state) {
  portENTER_CRITICAL(&statsMux);
  copyStr(otaState, sizeof(otaState), state);
  portEXIT_CRITICAL(&statsMux);
}

void noteRebootReason(const char* reason) {
  portENTER_CRITICAL(&statsMux);
  copyStr(rebootReason, sizeof(rebootReason), reason);
  portEXIT_CRITICAL(&statsMux);
}

void noteWifiReconnect(const char* reason) {
  portENTER_CRITICAL(&statsMux);
  wifiReconnects++;
  copyStr(wifiLastDisconnectReason, sizeof(wifiLastDisconnectReason), reason);
  portEXIT_CRITICAL(&statsMux);
}

void noteWifiDisconnect(const char* reason) {
  portENTER_CRITICAL(&statsMux);
  copyStr(wifiLastDisconnectReason, sizeof(wifiLastDisconnectReason), reason);
  portEXIT_CRITICAL(&statsMux);
}

void noteLog(const char* line) {
  if (!line) return;
  portENTER_CRITICAL(&statsMux);
  strncpy(logRing[logHead], line, 127); logRing[logHead][127] = '\0';
  logHead = (logHead + 1) % LOG_RING_SIZE;
  if (logCount < LOG_RING_SIZE) logCount++;
  portEXIT_CRITICAL(&statsMux);
}

String getLogJson() {
  String out = "[";
  portENTER_CRITICAL(&statsMux);
  uint16_t start = (logHead + LOG_RING_SIZE - logCount) % LOG_RING_SIZE;
  for (uint16_t i = 0; i < logCount; i++) {
    if (i) out += ",";
    out += "\"";
    for (const char* s = logRing[(start + i) % LOG_RING_SIZE]; *s; s++) {
      if (*s == '"' || *s == '\\') out += "\\";
      if (*s == '\n') out += "\\n"; else out += *s;
    }
    out += "\"";
  }
  portEXIT_CRITICAL(&statsMux);
  out += "]";
  return out;
}

Snapshot get() {
  Snapshot s;
  portENTER_CRITICAL(&statsMux);
  s.transportConnected = transportConnected;
  copyStr(s.transportName, sizeof(s.transportName), transportName);
  copyStr(s.transportError, sizeof(s.transportError), transportError);
  s.transportSn = transportSn;
  s.cycleMs = cycleMs;
  s.cycleCount = cycleCount;
  s.failCount = failCount;
  s.lastCycleMs = lastCycleMs;
  s.lastOk = lastOk;
  s.lastPartial = lastPartial;
  s.blocksOk = blocksOk;
  s.blocksTotal = blocksTotal;
  copyStr(s.lastError, sizeof(s.lastError), lastError);
  s.discoveryFound = discoveryFound;
  copyStr(s.discoveryIp, sizeof(s.discoveryIp), discoveryIp);
  s.discoverySn = discoverySn;
  copyStr(s.discoveryError, sizeof(s.discoveryError), discoveryError);
  s.ingestSent = ingestSent;
  s.ingestFailed = ingestFailed;
  s.ingestSpool = ingestSpool;
  copyStr(s.ingestError, sizeof(s.ingestError), ingestError);
  copyStr(s.otaState, sizeof(s.otaState), otaState);
  copyStr(s.rebootReason, sizeof(s.rebootReason), rebootReason);
  s.wifiReconnects = wifiReconnects;
  copyStr(s.wifiLastDisconnectReason, sizeof(s.wifiLastDisconnectReason), wifiLastDisconnectReason);
  portEXIT_CRITICAL(&statsMux);
  return s;
}

}  // namespace RuntimeStats
