#include "HistoryBuffer.h"

namespace {

const int16_t NO_VALUE = INT16_MIN;

struct Point {
  uint32_t ts;      // unix seconds, 0 when NTP has not synced yet
  int16_t pv;       // W
  int16_t load;     // W
  int16_t grid;     // W
  int16_t battery;  // W
  int8_t soc;       // %, -1 when unknown
};

Point points[HistoryBuffer::CAPACITY];
uint16_t head = 0;      // index of the next write
uint16_t stored = 0;    // number of valid points, capped at CAPACITY
uint32_t lastStamp = 0;
bool haveStamp = false;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

int16_t clampW(float v) {
  if (v > 32000.0f) return 32000;
  if (v < -32000.0f) return -32000;
  return (int16_t)lroundf(v);
}

// Reads one numeric member; returns NO_VALUE when it was not in the snapshot.
int16_t readW(JsonVariantConst src) {
  if (src.isNull()) return NO_VALUE;
  return clampW(src.as<float>());
}

int8_t readSoc(JsonVariantConst src) {
  if (src.isNull()) return -1;
  const float v = src.as<float>();
  if (v < 0.0f || v > 100.0f) return -1;
  return (int8_t)lroundf(v);
}

}  // namespace

void HistoryBuffer::noteTelemetry(JsonVariantConst telemetry) {
  const uint32_t now = millis();
  if (haveStamp && (now - lastStamp) < (uint32_t)STEP_SECONDS * 1000UL) return;

  const JsonVariantConst pv = telemetry["pv"];
  float pvSum = 0.0f;
  bool havePv = false;
  static const char* pvKeys[] = {"pv1_w", "pv2_w", "pv3_w"};
  for (const char* key : pvKeys) {
    const JsonVariantConst v = pv[key];
    if (v.isNull()) continue;
    pvSum += v.as<float>();
    havePv = true;
  }

  Point p;
  p.ts = (uint32_t)time(nullptr);
  p.pv = havePv ? clampW(pvSum) : NO_VALUE;
  p.load = readW(telemetry["load"]["power_w"]);
  p.grid = readW(telemetry["grid"]["power_w"]);
  p.battery = readW(telemetry["battery"]["power_w"]);
  p.soc = readSoc(telemetry["battery"]["soc"]);

  portENTER_CRITICAL(&mux);
  points[head] = p;
  head = (uint16_t)((head + 1) % CAPACITY);
  if (stored < CAPACITY) stored++;
  portEXIT_CRITICAL(&mux);

  lastStamp = now;
  haveStamp = true;
}

String HistoryBuffer::json(uint16_t maxPoints) {
  if (maxPoints == 0) maxPoints = 1;
  if (maxPoints > CAPACITY) maxPoints = CAPACITY;

  // Static, not on the stack: 1440 points would not fit in the web task stack.
  // json() is called from the web task only, the mux protects the copy.
  static Point copy[HistoryBuffer::CAPACITY];
  uint16_t total = 0;
  portENTER_CRITICAL(&mux);
  total = stored;
  for (uint16_t i = 0; i < total; i++) {
    copy[i] = points[(head + CAPACITY - total + i) % CAPACITY];  // oldest first
  }
  portEXIT_CRITICAL(&mux);

  const uint16_t stride = (total + maxPoints - 1) / maxPoints;
  const uint16_t outStep = (uint16_t)(STEP_SECONDS * (stride == 0 ? 1 : stride));

  String out;
  out.reserve(1024 + (size_t)total * 40 / (stride == 0 ? 1 : stride));
  out += "{\"step_s\":";
  out += outStep;
  out += ",\"count\":";
  out += total;
  out += ",\"points\":[";

  bool first = true;
  for (uint16_t i = 0; i < total; i += stride) {
    const Point& p = copy[i];
    if (!first) out += ',';
    first = false;
    out += '[';
    out += p.ts;
    out += ',';
    if (p.pv == NO_VALUE) out += "null"; else out += p.pv;
    out += ',';
    if (p.load == NO_VALUE) out += "null"; else out += p.load;
    out += ',';
    if (p.grid == NO_VALUE) out += "null"; else out += p.grid;
    out += ',';
    if (p.battery == NO_VALUE) out += "null"; else out += p.battery;
    out += ',';
    if (p.soc < 0) out += "null"; else out += p.soc;
    out += ']';
  }

  out += "]}";
  return out;
}

void HistoryBuffer::clear() {
  portENTER_CRITICAL(&mux);
  head = 0;
  stored = 0;
  portEXIT_CRITICAL(&mux);
  lastStamp = 0;
  haveStamp = false;
}

uint16_t HistoryBuffer::count() {
  uint16_t n = 0;
  portENTER_CRITICAL(&mux);
  n = stored;
  portEXIT_CRITICAL(&mux);
  return n;
}
