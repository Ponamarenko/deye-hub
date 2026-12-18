#include "WriteGuard.h"
#include "RegisterMap.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <time.h>

namespace WriteGuard {

namespace {
constexpr uint32_t MIN_SPACING_MS = 400;
constexpr uint32_t WINDOW_MS = 60000;
constexpr uint8_t MAX_PER_WINDOW = 20;
constexpr uint32_t CMD_TTL_MS = 60000;
constexpr uint8_t CMD_SLOTS = 8;
constexpr uint8_t JOURNAL_CAPACITY = 64;
constexpr size_t JOURNAL_MAX_BYTES = 16 * 1024;
constexpr char JOURNAL_PATH[] = "/writes.log";
constexpr char JOURNAL_TEMP_PATH[] = "/writes.tmp";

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

JournalEntry journal[JOURNAL_CAPACITY];
JournalEntry compactSnapshot[JOURNAL_CAPACITY];
JournalEntry apiSnapshot[JOURNAL_CAPACITY];
uint8_t journalNext = 0;
uint8_t journalCount = 0;

bool findRule(uint16_t addr, const RegDescriptor*& out) {
  const RegDescriptor* d = RegisterMap::find(addr);
  if (!d || (d->access != REG_WRITE && d->access != REG_READ_WRITE)) return false;
  out = d;
  return true;
}

void appendEntry(File& file, const JournalEntry& e) {
  StaticJsonDocument<192> doc;
  doc["ts"] = e.ts;
  doc["addr"] = e.addr;
  doc["value"] = e.value;
  doc["ok"] = e.ok;
  if (e.error[0] != '\0') doc["error"] = e.error;
  String line;
  serializeJson(doc, line);
  line += '\n';
  file.print(line);
}

void compactJournalFile() {
  uint8_t count = 0;
  portENTER_CRITICAL(&guardMux);
  count = journalCount;
  const uint8_t oldest = journalCount == JOURNAL_CAPACITY ? journalNext : 0;
  for (uint8_t i = 0; i < count; ++i) {
    compactSnapshot[i] = journal[(oldest + i) % JOURNAL_CAPACITY];
  }
  portEXIT_CRITICAL(&guardMux);

  File tmp = LittleFS.open(JOURNAL_TEMP_PATH, "w");
  if (!tmp) return;
  for (uint8_t i = 0; i < count; ++i) appendEntry(tmp, compactSnapshot[i]);
  tmp.flush();
  tmp.close();

  LittleFS.remove("/writes.bak");
  if (LittleFS.exists(JOURNAL_PATH)) LittleFS.rename(JOURNAL_PATH, "/writes.bak");
  if (LittleFS.rename(JOURNAL_TEMP_PATH, JOURNAL_PATH)) {
    LittleFS.remove("/writes.bak");
  } else if (LittleFS.exists("/writes.bak")) {
    LittleFS.rename("/writes.bak", JOURNAL_PATH);
  }
}

void persistEntry(const JournalEntry& e) {
  File file = LittleFS.open(JOURNAL_PATH, "a");
  if (!file) {
    Serial.println("WriteGuard: cannot append journal to LittleFS");
    return;
  }
  appendEntry(file, e);
  const size_t bytes = file.size();
  file.flush();
  file.close();
  if (bytes > JOURNAL_MAX_BYTES) compactJournalFile();
}

}  // namespace

bool writesEnabled(bool readOnly, bool localLock) {
  // Production firmware is absolutely read-only - no writes allowed
  // This cannot be overridden by configuration or local lock
  return false;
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

void loadJournal() {
  File file = LittleFS.open(JOURNAL_PATH, "r");
  if (!file) return;
  uint16_t loaded = 0;
  while (file.available()) {
    String line = file.readStringUntil('\n');
    if (line.isEmpty()) continue;
    StaticJsonDocument<192> doc;
    if (deserializeJson(doc, line)) continue;
    JournalEntry e{};
    e.ts = doc["ts"] | 0UL;
    e.addr = doc["addr"] | 0;
    e.value = doc["value"] | 0;
    e.ok = doc["ok"] | false;
    const char* error = doc["error"] | "";
    strncpy(e.error, error, sizeof(e.error) - 1);
    e.error[sizeof(e.error) - 1] = '\0';
    portENTER_CRITICAL(&guardMux);
    journal[journalNext] = e;
    journalNext = (journalNext + 1) % JOURNAL_CAPACITY;
    if (journalCount < JOURNAL_CAPACITY) journalCount++;
    portEXIT_CRITICAL(&guardMux);
    ++loaded;
  }
  file.close();
  Serial.printf("WriteGuard: restored %u journal entries from LittleFS\n", loaded);
}

void record(uint16_t addr, uint16_t value, bool ok, const char* error) {
  JournalEntry entry{};
  entry.ts = (uint32_t)time(nullptr);
  entry.addr = addr;
  entry.value = value;
  entry.ok = ok;
  strncpy(entry.error, error ? error : "", sizeof(entry.error) - 1);
  entry.error[sizeof(entry.error) - 1] = '\0';

  portENTER_CRITICAL(&guardMux);
  journal[journalNext] = entry;
  journalNext = (journalNext + 1) % JOURNAL_CAPACITY;
  if (journalCount < JOURNAL_CAPACITY) journalCount++;
  portEXIT_CRITICAL(&guardMux);

  persistEntry(entry);
  Serial.printf("WriteGuard: 0x%04X = %u %s%s\n", addr, value, ok ? "ok" : "FAILED",
                (error && *error) ? " " : "");
  if (error && *error) Serial.println(error);
}

String journalJson() {
  uint8_t count = 0;
  portENTER_CRITICAL(&guardMux);
  count = journalCount;
  for (uint8_t i = 0; i < count; ++i) {
    const uint8_t idx = (journalNext + JOURNAL_CAPACITY - 1 - i) % JOURNAL_CAPACITY;
    apiSnapshot[i] = journal[idx];
  }
  portEXIT_CRITICAL(&guardMux);

  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.to<JsonArray>();
  for (uint8_t i = 0; i < count; ++i) {
    const JournalEntry& e = apiSnapshot[i];
    JsonObject o = arr.createNestedObject();
    o["ts"] = e.ts;
    o["addr"] = e.addr;
    o["value"] = e.value;
    o["ok"] = e.ok;
    if (e.error[0] != '\0') o["error"] = e.error;
  }
  String out;
  serializeJson(doc, out);
  return out;
}

}  // namespace WriteGuard
