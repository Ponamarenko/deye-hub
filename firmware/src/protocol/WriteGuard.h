#pragma once

#include <Arduino.h>

// Safety net for every write that reaches the inverter.
//
// Owns three things the poller and MQTT commands must not bypass:
//   1. a whitelist with per-register ranges (no arbitrary register writes);
//   2. a rate limit (spacing + writes per minute) to protect inverter flash;
//   3. command deduplication by cmd_id with a TTL, so a retried MQTT message
//      does not write twice.
// Also keeps a small journal of the last writes for /api/writes.
namespace WriteGuard {

// Returns false and fills err when addr/value is not an allowed write.
bool check(uint16_t addr, uint16_t value, String& err);

// Call once per accepted write; returns false when the rate limit is hit.
bool allowRate(String& err);

// true if this cmd_id was already accepted within the TTL (60 s).
bool seenCommand(const String& cmdId);

// Remember cmd_id only after the command actually reached the queue.
void markCommand(const String& cmdId);

// Load and persist a bounded journal in LittleFS.
void loadJournal();

// Record the outcome in the persistent journal.
void record(uint16_t addr, uint16_t value, bool ok, const char* error);

// Newest-first JSON array of the last writes.
String journalJson();

// Effective permission: absolute production read-only.
// In production, no writes are allowed regardless of config or local lock.
bool writesEnabled(bool readOnly, bool localLock);

}  // namespace WriteGuard
