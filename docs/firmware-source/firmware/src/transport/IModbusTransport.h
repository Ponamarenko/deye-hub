#pragma once

#include <Arduino.h>

class IModbusTransport {
public:
  virtual ~IModbusTransport() = default;
  
  // Connection management
  virtual bool connect() = 0;
  virtual void disconnect() = 0;
  virtual bool isConnected() const = 0;
  virtual const char* getTransportName() const = 0;
  
  // Modbus operations
  // Read Holding Registers (FC 0x03)
  // Returns true on success, false on timeout/error
  // maxRegisters: maximum registers to read in one request (16 for BLE, 64 for others)
  virtual bool readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters = 16) = 0;
  
  // Write Multiple Registers (FC 0x10) - Deye only accepts FC 0x10 even for single register
  virtual bool writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) = 0;
  
  // Get last error message
  virtual const char* getLastError() const = 0;
  
  // Serial actually used inside the transport header (0 = not known yet).
  // Solarman V5 overrides it so /status can show the learned logger serial.
  virtual uint32_t getSerial() const { return 0; }

  // Largest FC03 register block this transport can carry in one request.
  // BLE/WiBLE is limited to 16; Modbus-RTU and Solarman V5 allow more.
  virtual uint16_t maxBlockRegisters() const { return 64; }

  // Diagnostic counters (Solarman overrides; others report 0).
  virtual uint32_t getStatTimeouts() const { return 0; }
  virtual uint32_t getStatLateDropped() const { return 0; }
  virtual uint32_t getStatBadReplies() const { return 0; }
  virtual uint32_t getStatReconnects() const { return 0; }
  virtual uint32_t getStatRttAvgMs() const { return 0; }
  virtual uint32_t getStatRttMaxMs() const { return 0; }
  virtual uint32_t getStatStaleReplies() const { return 0; }
  virtual uint32_t getStatWrongSerial() const { return 0; }
  virtual uint8_t getStatStaleDistanceLast() const { return 0; }
  virtual uint32_t getStatLateReplyMaxMs() const { return 0; }
  virtual uint32_t getStatDrainedBytesAfterConnect() const { return 0; }

  // Transport-specific settings
  virtual void setTimeout(uint32_t timeoutMs) = 0;
  virtual uint32_t getTimeout() const = 0;
  virtual void setReadOnly(bool readOnly) = 0;

  // Absolute millis() deadline for one poll cycle (0 = no limit). Transports
  // abort waits/retries once the deadline passes so a cycle never exceeds 60 s.
  virtual void setCycleDeadlineMs(uint32_t deadlineMs) { (void)deadlineMs; }
  virtual bool getReadOnly() const = 0;
};