#pragma once

#include "IModbusTransport.h"
#include <HardwareSerial.h>

class Rs485Transport : public IModbusTransport {
private:
  HardwareSerial& serial;
  int dePin = -1; // DE/RE pin for half-duplex control (-1 for auto-direction)
  uint8_t slaveID;
  uint32_t timeoutMs = 1000;
  uint32_t baudRate = 9600;
  String lastError;
  bool connected = false;
  bool serialStarted = false;
  int8_t rxPin;
  int8_t txPin;
  bool readOnly = true;
  
  // Internal methods
  void setDE(bool enable);
  bool sendRequest(const uint8_t* request, size_t reqLen, uint8_t* response, size_t& respLen);
  uint16_t calculateCRC16(const uint8_t* data, size_t len);
  uint32_t calculateInterCharTimeout(uint16_t byteCount);
  
public:
  Rs485Transport(HardwareSerial& serialPort, int dePin = -1, int8_t rxPin = 13, int8_t txPin = 12);
  ~Rs485Transport() override;
  
  bool connect() override;
  void disconnect() override;
  bool isConnected() const override { return connected; }
  const char* getTransportName() const override { return "RS-485 Modbus RTU"; }
  
  bool readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters = 64) override;
  bool writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) override;
  
  const char* getLastError() const override { return lastError.c_str(); }
  
  void setTimeout(uint32_t timeoutMs) override { this->timeoutMs = timeoutMs; }
  uint32_t getTimeout() const override { return timeoutMs; }
  void setReadOnly(bool readOnly) override { this->readOnly = readOnly; }
  bool getReadOnly() const override { return readOnly; }
  
  void setBaudRate(uint32_t baud) { baudRate = baud; }
  void setSlaveID(uint8_t id) { slaveID = id; }
  void setDEPin(int pin) { dePin = pin; if (pin >= 0) pinMode(pin, OUTPUT); }
};