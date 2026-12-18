#pragma once

#include "IModbusTransport.h"
#include <NimBLEDevice.h>
#include <vector>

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
  
  // Response buffer for fragmented notifications
  String responseBuffer;
  size_t expectedResponseLen = 0;
  SemaphoreHandle_t responseSemaphore = nullptr;
  bool responseComplete = false;

  // Static instance used by the NimBLE notification callback.
  static BleWibleTransport* s_instance;
  static bool s_enabled;
  
  // Internal methods
  bool discoverServices();
  bool sendATCommand(const String& cmd, String& response, uint32_t timeoutMs = 5000);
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
  uint16_t maxBlockRegisters() const override { return 16; }
  
  bool readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters = 16) override;
  bool writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) override;
  
  const char* getLastError() const override { return lastError.c_str(); }
  
  void setTimeout(uint32_t timeoutMs) override { this->timeoutMs = timeoutMs; }
  uint32_t getTimeout() const override { return timeoutMs; }
  void setReadOnly(bool readOnly) override { this->readOnly = readOnly; }
  bool getReadOnly() const override { return readOnly; }
  
  void setKeepConnected(bool keep) { keepConnected = keep; }
  static void setEnabled(bool enabled);
  static bool isEnabled() { return s_enabled; }

  struct BleDevice {
    String mac;
    String name;
    int rssi = 0;
  };

  // Scan for nearby BLE devices (all). Returns count found.
  static int scanDevices(std::vector<BleDevice>& out, uint32_t timeoutMs = 5000);

  // Scan for nearby Deye WiBLE loggers. Returns true and fills mac/name on success.
  static bool discover(String& outMac, String& outName, uint32_t timeoutMs = 5000);
};