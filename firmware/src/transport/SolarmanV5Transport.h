#pragma once

#include "IModbusTransport.h"
#include <WiFi.h>

class SolarmanV5Transport : public IModbusTransport {
private:
  WiFiClient tcpClient;
  String inverterIP;
  uint32_t inverterSN;
  uint8_t slaveID;
  bool connected = false;
  uint32_t timeoutMs = 5000;
  String lastError;
  uint16_t sequenceNumber = 0;
  bool readOnly = true;
  bool serialLearned = false;
  uint32_t statTimeouts = 0, statLateDropped = 0, statBadReplies = 0, statReconnects = 0;
  uint32_t statStaleReplies = 0;
  uint32_t statWrongSerial = 0;
  uint32_t statDrainedBytesAfterConnect = 0;
  uint8_t statStaleDistanceLast = 0;
  uint32_t statLateReplyMaxMs = 0;
  uint32_t cycleDeadlineMs = 0;
  uint8_t consecutiveTimeouts = 0;
  uint8_t statStaleLogs = 0;
  bool staleWarned = false;
  uint8_t staleWindow[20] = {0};
  uint8_t staleWindowIdx = 0;
  uint8_t staleWindowCount = 0;
  uint32_t statRttSumMs = 0, statRttCount = 0, statRttMaxMs = 0;
  // SN adoption protection: require 3 consecutive frames with same SN before adopting
  uint32_t pendingSN = 0;
  uint8_t pendingSNCount = 0;
  
  enum class WireMode : uint8_t { UNKNOWN, SOLARMAN_V5, RAW_MODBUS };
  WireMode wireMode = WireMode::UNKNOWN;
  
  // Solarman V5 frame constants
  static constexpr uint8_t FRAME_START = 0xA5;
  static constexpr uint8_t FRAME_END = 0x15;
  static constexpr uint16_t CTRL_CODE_REQUEST = 0x4510;
  static constexpr uint16_t CTRL_CODE_RESPONSE = 0x1510;
  
  // Internal methods
  bool sendFrame(const uint8_t* mb, size_t mbLen, uint8_t* response, size_t& responseLen, uint32_t responseTimeoutMs = 0, bool* responseWasRaw = nullptr);
  void drainStaleInput();  // bounded flush of stale RX bytes before a request
  void drainAfterConnect();  // Task A2: bounded drain right after connect
  bool sendRawFrame(const uint8_t* mb, size_t mbLen, uint8_t* response, size_t& responseLen, uint32_t responseTimeoutMs, bool* responseWasRaw);
  uint16_t calculateCRC16(const uint8_t* data, size_t len);
  uint8_t calculateChecksum(const uint8_t* data, size_t len);
  bool readResponse(uint8_t seqLow, uint8_t* out, size_t maxLen, size_t& outLen, uint32_t responseTimeoutMs, bool* responseWasRaw);
  
public:
  SolarmanV5Transport(const String& ip, uint32_t sn, uint8_t slaveID = 1);
  ~SolarmanV5Transport() override;
  
  bool connect() override;
  void disconnect() override;
  bool isConnected() const override { return connected; }
  const char* getTransportName() const override { return "WiFi Solarman V5"; }
  
  bool readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters = 64) override;
  bool writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) override;
  
  const char* getLastError() const override { return lastError.c_str(); }
  
  void setTimeout(uint32_t timeoutMs) override { this->timeoutMs = timeoutMs; }
  uint32_t getTimeout() const override { return timeoutMs; }
  void setReadOnly(bool /*readOnly*/) override { this->readOnly = true; }
  bool getReadOnly() const override { return readOnly; }
  void setCycleDeadlineMs(uint32_t deadlineMs) override { cycleDeadlineMs = deadlineMs; }

  // The logger serial is only needed inside the V5 header. With SN = 0 the
  // frame carries zeros and the serial is adopted from the first reply.
  uint32_t getSerial() const override { return inverterSN; }
  uint32_t getStatTimeouts() const override { return statTimeouts; }
  uint32_t getStatLateDropped() const override { return statLateDropped; }
  uint32_t getStatBadReplies() const override { return statBadReplies; }
  uint32_t getStatReconnects() const override { return statReconnects; }
  uint32_t getStatRttAvgMs() const override { return statRttCount ? statRttSumMs / statRttCount : 0; }
  uint32_t getStatRttMaxMs() const override { return statRttMaxMs; }
  uint32_t getStatStaleReplies() const override { return statStaleReplies; }
  uint32_t getStatWrongSerial() const override { return statWrongSerial; }
  uint8_t getStatStaleDistanceLast() const { return statStaleDistanceLast; }
  uint32_t getStatLateReplyMaxMs() const { return statLateReplyMaxMs; }
  uint32_t getStatDrainedBytesAfterConnect() const { return statDrainedBytesAfterConnect; }
  void setSerial(uint32_t sn) { inverterSN = sn; serialLearned = sn != 0; }
  void setIP(const String& ip) { disconnect(); inverterIP = ip; wireMode = WireMode::UNKNOWN; }
};