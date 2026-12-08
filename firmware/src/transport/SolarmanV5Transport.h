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
  uint32_t timeoutMs = 3000;  // Default 3000ms as per requirement
  String lastError;
  uint16_t sequenceNumber = 0;
  bool readOnly = true;
  
  // Retry/desync handling
  int consecutiveFailures = 0;
  uint32_t lastRequestMs = 0;
  static constexpr uint32_t MIN_REQUEST_INTERVAL_MS = 250;
  static constexpr uint32_t POST_ANOMALY_WAIT_MS = 700;
  static constexpr uint32_t DRAIN_PAUSE_MS = 200;
  static constexpr int MAX_RETRIES = 3;
  static constexpr int MAX_CONSECUTIVE_FAILURES = 3;
  
  // Solarman V5 frame constants
  static constexpr uint8_t FRAME_START = 0xA5;
  static constexpr uint8_t FRAME_END = 0x15;
  static constexpr uint16_t CTRL_CODE_REQUEST = 0x4510;
  static constexpr uint16_t CTRL_CODE_RESPONSE = 0x1510;
  
  // Internal methods
  bool sendFrame(const uint8_t* mb, size_t mbLen, uint8_t* response, size_t& responseLen);
  uint16_t calculateCRC16(const uint8_t* data, size_t len);
  uint8_t calculateChecksum(const uint8_t* data, size_t len);
  bool readResponse(uint8_t seqLow, uint8_t* out, size_t maxLen, size_t& outLen);
  void drainSocket(uint32_t pauseMs);
  void logFailure(uint16_t addr, uint16_t count, size_t bytesReceived, uint32_t elapsedMs, int attempt);
  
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
  void setReadOnly(bool readOnly) override { this->readOnly = readOnly; }
  bool getReadOnly() const override { return readOnly; }
};