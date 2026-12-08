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

void noteWake(bool fromDeepSleep);
void noteOtaState(const char* state);
void noteRebootReason(const char* reason);

struct Snapshot {
  bool transportConnected;
  char transportName[32];
  char transportError[64];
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
  char otaState[24];
  char rebootReason[48];
};

Snapshot get();

}  // namespace RuntimeStats
