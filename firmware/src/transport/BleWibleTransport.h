#pragma once

#include "IModbusTransport.h"
#include <NimBLEDevice.h>

class BleWibleTransport : public IModbusTransport {
private:
  NimBLEClient* client = nullptr;
  NimBLERemoteCharacteristic* writeChar = nullptr;
  NimBLERemoteCharacteristic* notifyChar = nullptr;
  bool connected = false;
  uint32_t timeoutMs = 5000;
  String lastError;
  String targetMac;
  String targetName;
  bool keepConnected = false;
  bool readOnly = true;
  
  // BLE UUIDs
  static constexpr const char* SERVICE_UUID_1 = "00000922-0000-1000-8000-00805f9b34fb";
  static constexpr const char* WRITE_UUID_1 = "0000fec7-0000-1000-8000-00805f9b34fb";
  static constexpr const char* NOTIFY_UUID_1 = "0000fed8-0000-1000-8000-00805f9b34fb";
  
  static constexpr const char* SERVICE_UUID_2 = "0000fee7-0000-1000-8000-00805f9b34fb";
  static constexpr const char* WRITE_UUID_2 = "0000fec7-0000-1000-8000-00805f9b34fb";
  static constexpr const char* NOTIFY_UUID_2 = "0000fed6-0000-1000-8000-00805f9b34fb";
  
  // Bounded response assembly. BLE notifications may split one AT/Modbus reply.
  static constexpr size_t RESPONSE_BUFFER_SIZE = 768;
  char responseBuffer[RESPONSE_BUFFER_SIZE] = {};
  volatile size_t responseLength = 0;
  volatile size_t expectedResponseLen = 0; // Modbus bytes expected inside +ok=<HEX>
  SemaphoreHandle_t responseSemaphore = nullptr;
  volatile bool responseComplete = false;
  volatile bool responseOverflow = false;
  portMUX_TYPE responseMux = portMUX_INITIALIZER_UNLOCKED;
  static BleWibleTransport* activeInstance;
  
  // Internal methods
  bool discoverServices();
  bool sendATCommand(const String& cmd, String& response, uint32_t timeoutMs = 5000, size_t expectedBinaryResponseLen = 0);
  bool sendModbusFrame(const uint8_t* frame, size_t frameLen, uint8_t* response, size_t& responseLen);
  static void notifyCallback(NimBLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool isNotify);
  uint16_t calculateCRC16(const uint8_t* data, size_t len);
  bool waitForResponse(uint32_t timeoutMs);
  
public:
  BleWibleTransport(const String& mac, const String& name, bool keepConnected);
  ~BleWibleTransport();
  
  bool connect() override;
  void disconnect() override;
  bool isConnected() const override { return connected; }
  const char* getTransportName() const override { return "BLE WiBLE"; }
  
  bool readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters = 16) override;
  bool writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) override;
  
  const char* getLastError() const override { return lastError.c_str(); }
  
  void setTimeout(uint32_t timeoutMs) override { this->timeoutMs = timeoutMs; }
  uint32_t getTimeout() const override { return timeoutMs; }
  void setReadOnly(bool readOnly) override { this->readOnly = readOnly; }
  bool getReadOnly() const override { return readOnly; }
  
  void setKeepConnected(bool keep) { keepConnected = keep; }
};