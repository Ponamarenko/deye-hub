#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "../config/ConfigManager.h"

// Pushes telemetry to the server over HTTP(S) as an alternative to MQTT.
//
// Every POST carries the ingest envelope the server needs to deduplicate and
// to tell real time from uptime:
//   device_id, fw, boot_id, seq, ts, ts_quality, kind
//
// Realtime snapshots are sent once and dropped if they fail. Five-minute
// aggregates (pv/load/grid/battery average + last SOC) are written to a spool
// file and replayed later, so a Wi-Fi outage does not lose history: 864
// records = 72 hours at one record per 5 minutes.
class IngestClient {
public:
  explicit IngestClient(ConfigManager& config);

  // Called by the poller with the last successful telemetry snapshot.
  void submit(JsonDocument& telemetry);

  // Called from the network task. Never blocks longer than the HTTP timeout.
  void loop();

  bool isEnabled() const;
  bool isTlsSessionActive() const { return tlsSessionActive; }

  const char* getLastError() const { return lastError.c_str(); }
  uint32_t getSentCount() const { return sentCount; }
  uint32_t getFailedCount() const { return failedCount; }
  uint16_t getSpoolCount() const;

private:
  struct Sample {
    bool valid;
    int16_t pvW;
    int16_t loadW;
    int16_t gridW;
    int16_t battW;
    uint8_t soc;
  };

  struct AggRecord {
    uint32_t bucket;      // bucket start, unix seconds (0 = uptime based)
    uint16_t samples;
    int16_t pvW;
    int16_t loadW;
    int16_t gridW;
    int16_t battW;
    uint8_t soc;
  } __attribute__((packed));

  static constexpr uint16_t BUCKET_SEC = 300;
  static constexpr size_t MAX_SPOOL_RECORDS = 864;  // 72 h
  static constexpr size_t MAX_SPOOL_BYTES = MAX_SPOOL_RECORDS * sizeof(AggRecord) * 2;
  static constexpr const char* SPOOL_PATH = "/ingest.spool";

  ConfigManager& config;
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

  // Latest snapshot handed over by the poller.
  String pendingJson;
  bool hasPending = false;
  Sample pendingSample = {};

  // Aggregate accumulator (owned by the network task).
  uint32_t bucketStart = 0;
  uint32_t bucketSumPv = 0;
  uint32_t bucketSumLoad = 0;
  int32_t bucketSumGrid = 0;
  int32_t bucketSumBatt = 0;
  uint16_t bucketSamples = 0;
  uint8_t bucketSoc = 0;
  bool bucketActive = false;

  uint32_t seq = 0;
  uint32_t sentCount = 0;
  uint32_t failedCount = 0;
  uint32_t lastAttemptMs = 0;
  char bootId[9] = {0};
  String lastError;
  volatile bool tlsSessionActive = false;

  bool postJson(const String& payload);
  bool sendTelemetry();
  bool sendAggregate(const AggRecord& rec);
  void accumulate(const Sample& s);
  void flushBucket();
  String buildEnvelope(const char* kind);

  bool spoolAppend(const AggRecord& rec);
  bool spoolPeek(AggRecord& rec);
  void spoolDropFirst();
};
