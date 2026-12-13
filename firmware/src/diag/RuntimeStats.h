#pragma once

#include <Arduino.h>

// Counters shared by the poller task and the web task. Kept in one small
// namespace so /status can explain *why* data is missing instead of only
// showing the last snapshot.
namespace RuntimeStats {

void setTransport(bool connected, const char* name, const char* lastError);

void noteCycle(uint32_t cycleMs, bool ok, uint8_t blocksOk, uint8_t blocksTotal,
               bool partial, const char* lastError);

void noteDiscovery(bool found, const String& ip, uint32_t sn, const String& error);

// Serial the Solarman transport actually puts in the V5 header (0 = none yet).
void noteTransportSerial(uint32_t sn);

void noteIngest(uint32_t sent, uint32_t failed, uint16_t spool, const char* lastError);

void noteWake(bool fromDeepSleep);
void noteOtaState(const char* state);
void noteRebootReason(const char* reason);

// Wi-Fi metrics
void noteWifiReconnect(const char* reason);
void noteWifiDisconnect(const char* reason);
void noteLog(const char* line);
String getLogJson();

struct Snapshot {
  bool transportConnected;
  char transportName[32];
  char transportError[64];
  uint32_t transportSn;
  uint32_t cycleMs;
  uint32_t cycleCount;
  uint32_t failCount;
  uint32_t lastCycleMs;
  bool lastOk;
  bool lastPartial;
  uint8_t blocksOk;
  uint8_t blocksTotal;
  char lastError[64];
  bool discoveryFound;
  char discoveryIp[20];
  uint32_t discoverySn;
  char discoveryError[48];
  uint32_t ingestSent;
  uint32_t ingestFailed;
  uint16_t ingestSpool;
  char ingestError[48];
  char otaState[24];
  char rebootReason[48];
  // Wi-Fi metrics
  uint32_t wifiReconnects;
  char wifiLastDisconnectReason[32];
};

Snapshot get();

}  // namespace RuntimeStats
