#include "IngestClient.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <esp_system.h>
#include "version.h"
#include "../network/NetworkManager.h"
#include "../protocol/TelemetryCache.h"

extern NetworkManager network;

namespace {

struct TlsCoordinatorGuard {
  NetworkManager& manager;
  bool active;
  ~TlsCoordinatorGuard() { if (active) manager.endExclusiveTlsSession(); }
};

// The board may not have a CA bundle; https works but without pinning. Kept
// explicit so this is a known limitation, not a silent one.
constexpr uint32_t HTTP_TIMEOUT_MS = 5000;

const char* tsQuality(uint32_t& ts) {
  time_t now = time(nullptr);
  if (now > 1600000000) {
    ts = (uint32_t)now;
    return "ntp";
  }
  ts = millis() / 1000;
  return "uptime";
}

}  // namespace

IngestClient::IngestClient(ConfigManager& config) : config(config) {
  snprintf(bootId, sizeof(bootId), "%08lX", (unsigned long)esp_random());
}

bool IngestClient::isEnabled() const {
  return !config.getIngestUrl().isEmpty();
}

void IngestClient::submit(JsonDocument& telemetry) {
  if (!isEnabled()) return;

  Sample s = {};
  JsonVariantConst pv = telemetry["pv"];
  JsonVariantConst load = telemetry["load"];
  JsonVariantConst grid = telemetry["grid"];
  JsonVariantConst bat = telemetry["battery"];

  if (!pv.isNull() || !load.isNull() || !grid.isNull() || !bat.isNull()) {
    s.valid = true;
    s.pvW = (int16_t)(pv["pv1_w"] | 0) + (int16_t)(pv["pv2_w"] | 0);
    s.loadW = (int16_t)(load["power_w"] | 0);
    s.gridW = (int16_t)(grid["power_w"] | 0);
    s.battW = (int16_t)(bat["power_w"] | 0);
    int soc = bat["soc"] | -1;
    s.soc = (soc < 0) ? 0 : (uint8_t)min(soc, 100);
  }

  String json;
  serializeJson(telemetry, json);

  portENTER_CRITICAL(&mux);
  pendingJson = json;
  pendingSample = s;
  hasPending = true;
  portEXIT_CRITICAL(&mux);
}

uint16_t IngestClient::getSpoolCount() const {
  File f = LittleFS.open(SPOOL_PATH, "r");
  if (!f) return 0;
  size_t size = f.size();
  f.close();
  return (uint16_t)min((size_t)MAX_SPOOL_RECORDS, size / sizeof(AggRecord));
}

bool IngestClient::postJson(const String& payload) {
  String url = config.getIngestUrl();
  url.trim();
  if (url.isEmpty()) return false;

  String token = config.getIngestToken();

  const bool useTls = url.startsWith("https://");
  String admissionError;
  if (useTls && !network.beginExclusiveTlsSession(admissionError)) {
    lastError = admissionError;
    return false;
  }
  TlsCoordinatorGuard tlsCoordinator{network, useTls};
  tlsSessionActive = useTls;

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setReuse(false);

  bool began = false;
  WiFiClientSecure secure;
  if (useTls) {
    secure.setInsecure();
    began = http.begin(secure, url);
  } else {
    began = http.begin(url);
  }
  if (!began) {
    tlsSessionActive = false;
    lastError = "bad ingest_url";
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-Id", config.getMqttClientId());
  if (!token.isEmpty()) http.addHeader("Authorization", "Bearer " + token);

  int code = http.POST(payload);
  http.end();
  tlsSessionActive = false;

  if (code >= 200 && code < 300) {
    lastError = "";
    return true;
  }
  lastError = "HTTP " + String(code);
  if (code < 0) lastError = "network error " + String(code);
  return false;
}

String IngestClient::buildEnvelope(const char* kind) {
  uint32_t ts = 0;
  const char* quality = tsQuality(ts);

  StaticJsonDocument<512> doc;
  doc["device_id"] = config.getMqttClientId();
  doc["fw"] = DEYE_HUB_VERSION;
  doc["boot_id"] = bootId;
  doc["seq"] = ++seq;
  doc["ts"] = ts;
  doc["ts_quality"] = quality;
  doc["kind"] = kind;
  doc["uptime_ms"] = millis();

  String out;
  serializeJson(doc, out);
  // Turn the flat envelope into an object we can extend with the payload.
  out.remove(out.length() - 1);  // drop trailing '}'
  out += ",";
  return out;
}

bool IngestClient::sendTelemetry() {
  String json;
  portENTER_CRITICAL(&mux);
  json = pendingJson;
  hasPending = false;
  portEXIT_CRITICAL(&mux);

  if (json.isEmpty()) return true;

  String body = buildEnvelope("telemetry");
  body += "\"telemetry\":";
  body += json;
  body += "}";

  bool ok = postJson(body);
  if (ok) {
    sentCount++;
  } else {
    failedCount++;
  }
  return ok;
}

bool IngestClient::sendAggregate(const AggRecord& rec) {
  StaticJsonDocument<256> agg;
  agg["bucket"] = rec.bucket;
  agg["bucket_sec"] = BUCKET_SEC;
  agg["samples"] = rec.samples;
  agg["pv_w"] = rec.pvW;
  agg["load_w"] = rec.loadW;
  agg["grid_w"] = rec.gridW;
  agg["battery_w"] = rec.battW;
  agg["soc"] = rec.soc;

  String aggStr;
  serializeJson(agg, aggStr);

  String body = buildEnvelope("aggregate");
  body += "\"aggregate\":";
  body += aggStr;
  body += "}";

  bool ok = postJson(body);
  if (ok) {
    sentCount++;
    spoolDropFirst();
  } else {
    failedCount++;
  }
  return ok;
}

void IngestClient::accumulate(const Sample& s) {
  uint32_t now = 0;
  const char* q = tsQuality(now);
  const bool realTime = strcmp(q, "ntp") == 0;
  const uint32_t bucket = realTime ? (now / BUCKET_SEC) * BUCKET_SEC
                                   : (millis() / 1000 / BUCKET_SEC) * BUCKET_SEC;

  if (bucketActive && bucket != bucketStart) {
    flushBucket();
  }
  if (!bucketActive) {
    bucketStart = bucket;
    bucketActive = true;
    bucketSumPv = bucketSumLoad = 0;
    bucketSumGrid = bucketSumBatt = 0;
    bucketSamples = 0;
  }

  if (!s.valid) return;
  bucketSumPv += (uint32_t)max(0, (int)s.pvW);
  bucketSumLoad += (uint32_t)max(0, (int)s.loadW);
  bucketSumGrid += s.gridW;
  bucketSumBatt += s.battW;
  bucketSoc = s.soc;
  bucketSamples++;
}

void IngestClient::flushBucket() {
  if (!bucketActive || bucketSamples == 0) {
    bucketActive = false;
    return;
  }

  AggRecord rec = {};
  rec.bucket = bucketStart;
  rec.samples = bucketSamples;
  rec.pvW = (int16_t)(bucketSumPv / bucketSamples);
  rec.loadW = (int16_t)(bucketSumLoad / bucketSamples);
  rec.gridW = (int16_t)(bucketSumGrid / (int32_t)bucketSamples);
  rec.battW = (int16_t)(bucketSumBatt / (int32_t)bucketSamples);
  rec.soc = bucketSoc;

  spoolAppend(rec);
  bucketActive = false;
}

bool IngestClient::spoolAppend(const AggRecord& rec) {
  File f = LittleFS.open(SPOOL_PATH, "a");
  if (!f) {
    lastError = "spool open failed";
    return false;
  }
  if (f.size() + sizeof(rec) > MAX_SPOOL_BYTES) {
    f.close();
    spoolDropFirst();
    f = LittleFS.open(SPOOL_PATH, "a");
    if (!f) return false;
  }
  size_t written = f.write((const uint8_t*)&rec, sizeof(rec));
  f.close();
  return written == sizeof(rec);
}

bool IngestClient::spoolPeek(AggRecord& rec) {
  File f = LittleFS.open(SPOOL_PATH, "r");
  if (!f) return false;
  size_t read = f.read((uint8_t*)&rec, sizeof(rec));
  f.close();
  return read == sizeof(rec);
}

void IngestClient::spoolDropFirst() {
  File f = LittleFS.open(SPOOL_PATH, "r");
  if (!f) return;
  size_t size = f.size();
  if (size <= sizeof(AggRecord)) {
    f.close();
    LittleFS.remove(SPOOL_PATH);
    return;
  }

  File tmp = LittleFS.open("/ingest.tmp", "w");
  if (!tmp) {
    f.close();
    return;
  }
  f.seek(sizeof(AggRecord));
  uint8_t buf[128];
  while (f.available()) {
    size_t n = f.read(buf, sizeof(buf));
    if (n == 0) break;
    tmp.write(buf, n);
  }
  f.close();
  tmp.close();
  LittleFS.remove(SPOOL_PATH);
  LittleFS.rename("/ingest.tmp", SPOOL_PATH);
}

void IngestClient::loop() {
  if (!isEnabled() || WiFi.status() != WL_CONNECTED) return;

  const uint32_t now = millis();
  if (now - lastAttemptMs < 2000) return;
  lastAttemptMs = now;

  // Draining goes first: history is what a server cannot get from anywhere else.
  AggRecord rec;
  if (spoolPeek(rec)) {
    sendAggregate(rec);
    return;
  }

  // Account the sample, then send the realtime snapshot if one is waiting.
  Sample s;
  bool hasSample = false;
  portENTER_CRITICAL(&mux);
  if (hasPending) {
    s = pendingSample;
    hasSample = true;
  }
  portEXIT_CRITICAL(&mux);

  if (hasSample) {
    accumulate(s);
    sendTelemetry();
  } else {
    // Still roll the bucket so a quiet inverter closes its 5-minute window.
    accumulate(Sample{});
  }
}
