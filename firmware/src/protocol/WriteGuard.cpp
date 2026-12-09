#include "WriteGuard.h"
#include "RegisterMap.h"

#include <ArduinoJson.h>

namespace WriteGuard {

namespace {
constexpr uint32_t MIN_SPACING_MS = 400;
constexpr uint32_t WINDOW_MS = 60000;
constexpr uint8_t MAX_PER_WINDOW = 20;
constexpr uint32_t CMD_TTL_MS = 60000;
constexpr uint8_t CMD_SLOTS = 8;

struct JournalEntry {
  uint32_t ts;
  uint16_t addr;
  uint16_t value;
  bool ok;
  char error[40];
};

portMUX_TYPE guardMux = portMUX_INITIALIZER_UNLOCKED;

uint32_t lastWriteMs = 0;
uint32_t windowStart = 0;
uint8_t writesInWindow = 0;

char cmdIds[CMD_SLOTS][28];
uint32_t cmdTimes[CMD_SLOTS];
uint8_t cmdNext = 0;

JournalEntry journal[16];
uint8_t journalNext = 0;
uint8_t journalCount = 0;

// Look up a register in the shared map; only writable entries with a range
// are accepted.
bool findRule(uint16_t addr, const RegDescriptor*& out) {
  const RegDescriptor* d = RegisterMap::find(addr);
  if (!d) return false;
  if (d->access != REG_WRITE && d->access != REG_READ_WRITE) return false;
  out = d;
  return true;
}

}  // namespace

bool writesEnabled(bool readOnly, bool localLock) {
  return !readOnly && !localLock;
}

bool check(uint16_t addr, uint16_t value, String& err) {
  const RegDescriptor* rule = nullptr;
  if (!findRule(addr, rule)) {
    err = "register 0x";
    char buf[8];
    snprintf(buf, sizeof(buf), "%04X", addr);
    err += buf;
    err += " is not in the write whitelist";
    return false;
  }
  if (value < rule->minVal || value > rule->maxVal) {
    char buf[80];
    snprintf(buf, sizeof(buf), "value %u out of range %u..%u for 0x%04X",
             value, rule->minVal, rule->maxVal, addr);
    err = buf;
    return false;
  }
  return true;
}

bool allowRate(String& err) {
  const uint32_t now = millis();
  bool allowed = true;

  portENTER_CRITICAL(&guardMux);
  if (lastWriteMs != 0 && now - lastWriteMs < MIN_SPACING_MS) {
    allowed = false;
  } else {
    if (windowStart == 0 || now - windowStart >= WINDOW_MS) {
      windowStart = now;
      writesInWindow = 0;
    }
    if (writesInWindow >= MAX_PER_WINDOW) {
      allowed = false;
    } else {
      writesInWindow++;
      lastWriteMs = now;
    }
  }
  portEXIT_CRITICAL(&guardMux);

  if (!allowed) err = "write rate limit (max 20/min, 400 ms apart)";
  return allowed;
}

bool seenCommand(const String& cmdId) {
  if (cmdId.isEmpty()) return false;

  const uint32_t now = millis();
  bool seen = false;

  portENTER_CRITICAL(&guardMux);
  for (uint8_t i = 0; i < CMD_SLOTS; i++) {
    if (cmdIds[i][0] != '\0' && now - cmdTimes[i] < CMD_TTL_MS &&
        cmdId.equals(cmdIds[i])) {
      seen = true;
      break;
    }
  }
  portEXIT_CRITICAL(&guardMux);

  return seen;
}

void markCommand(const String& cmdId) {
  if (cmdId.isEmpty()) return;
  portENTER_CRITICAL(&guardMux);
  strncpy(cmdIds[cmdNext], cmdId.c_str(), sizeof(cmdIds[0]) - 1);
  cmdIds[cmdNext][sizeof(cmdIds[0]) - 1] = '\0';
  cmdTimes[cmdNext] = millis();
  cmdNext = (cmdNext + 1) % CMD_SLOTS;
  portEXIT_CRITICAL(&guardMux);
}

void record(uint16_t addr, uint16_t value, bool ok, const char* error) {
  portENTER_CRITICAL(&guardMux);
  JournalEntry& e = journal[journalNext];
  e.ts = (uint32_t)time(nullptr);
  e.addr = addr;
  e.value = value;
  e.ok = ok;
  strncpy(e.error, error ? error : "", sizeof(e.error) - 1);
  e.error[sizeof(e.error) - 1] = '\0';
  journalNext = (journalNext + 1) % 16;
  if (journalCount < 16) journalCount++;
  portEXIT_CRITICAL(&guardMux);

  Serial.printf("WriteGuard: 0x%04X = %u %s%s\n", addr, value, ok ? "ok" : "FAILED",
                (error && *error) ? " " : "");
  if (error && *error) Serial.println(error);
}

String journalJson() {
  StaticJsonDocument<2048> doc;
  JsonArray arr = doc.to<JsonArray>();

  portENTER_CRITICAL(&guardMux);
  for (uint8_t i = 0; i < journalCount; i++) {
    uint8_t idx = (journalNext + 16 - 1 - i) % 16;
    const JournalEntry& e = journal[idx];
    JsonObject o = arr.createNestedObject();
    o["ts"] = e.ts;
    o["addr"] = e.addr;
    o["value"] = e.value;
    o["ok"] = e.ok;
    if (e.error[0] != '\0') o["error"] = e.error;
  }
  portEXIT_CRITICAL(&guardMux);

  String out;
  serializeJson(doc, out);
  return out;
}

}  // namespace WriteGuard
