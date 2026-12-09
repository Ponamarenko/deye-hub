#include "Rs485Transport.h"

Rs485Transport::Rs485Transport(HardwareSerial& serialPort, int dePin, int8_t rxPin, int8_t txPin)
  : serial(serialPort), dePin(dePin), rxPin(rxPin), txPin(txPin) {
  if (dePin >= 0) {
    pinMode(dePin, OUTPUT);
    digitalWrite(dePin, LOW); // Receive mode by default
  }
}

Rs485Transport::~Rs485Transport() {
  disconnect();
}

void Rs485Transport::setDE(bool enable) {
  if (dePin >= 0) {
    digitalWrite(dePin, enable ? HIGH : LOW);
    if (enable) {
      delayMicroseconds(100); // DE assert time
    } else {
      delayMicroseconds(50); // DE deassert time
    }
  }
}

bool Rs485Transport::connect() {
  if (connected) return true;
  
  lastError = "";
  // UART pins are owned by this transport. Never reinitialize with -1/-1:
  // that silently detaches the pins configured by TransportManager.
  if (serialStarted) {
    serial.end();
    serialStarted = false;
  }
  serial.begin(baudRate, SERIAL_8N1, rxPin, txPin);
  serialStarted = true;
  delay(30);

  // Mark the physical UART ready before issuing the probe. readHoldingRegisters()
  // must not call connect() recursively while connect() is probing.
  connected = true;
  uint16_t testReg = 0;
  if (readHoldingRegisters(0x0000, 1, &testReg, 1)) {
    Serial.printf("RS485: Connected at %u baud, slave ID %d (RX=%d TX=%d)\n",
                  baudRate, slaveID, rxPin, txPin);
    return true;
  }

  if (lastError.isEmpty()) lastError = "No response from inverter";
  Serial.println("RS485: " + lastError);
  connected = false;
  serial.end();
  serialStarted = false;
  return false;
}

void Rs485Transport::disconnect() {
  connected = false;
  if (serialStarted) {
    serial.end();
    serialStarted = false;
    Serial.println("RS485: Disconnected");
  }
}

bool Rs485Transport::sendRequest(const uint8_t* request, size_t reqLen, uint8_t* response, size_t& respLen) {
  if (!connected) {
    lastError = "Not connected";
    return false;
  }
  
  // Clear receive buffer
  while (serial.available()) serial.read();
  
  // Switch to transmit mode
  setDE(true);
  
  // Send request
  serial.write(request, reqLen);
  serial.flush();
  
  // Switch to receive mode
  setDE(false);
  
  // Calculate expected response time (3.5 char times + response bytes)
  uint32_t interCharTimeout = calculateInterCharTimeout(reqLen);
  uint32_t start = millis();
  respLen = 0;
  
  while (millis() - start < timeoutMs) {
    if (serial.available()) {
      uint8_t b = serial.read();
      if (respLen < 256) {
        response[respLen++] = b;
      }
      start = millis(); // Reset timeout on each byte
    } else if (respLen > 0 && millis() - start > interCharTimeout) {
      // Inter-character timeout - frame complete
      break;
    }
    delay(1);
  }
  
  if (respLen == 0) {
    lastError = "Response timeout";
    return false;
  }
  
  return true;
}

uint32_t Rs485Transport::calculateInterCharTimeout(uint16_t byteCount) {
  // 3.5 character times at current baud rate
  // 1 char = 10 bits (start + 8 data + stop) at 9600 baud = ~1.04ms
  // 3.5 chars = ~3.6ms, but we use a minimum of 10ms for safety
  uint32_t charTime = (10000 / (baudRate / 1000)); // microseconds per char
  uint32_t calcTime = (35 * charTime * byteCount) / 10000 + 5; // ms (3.5 * charTime * byteCount / 1000)
  return max((uint32_t)10, calcTime); // ms
}

bool Rs485Transport::readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters) {
  if (!connected && !connect()) return false;
  
  if (count == 0 || !outBuffer) {
    lastError = "Invalid register read buffer/count";
    return false;
  }
  if (count > maxRegisters || count > 125) {
    lastError = "Count exceeds max registers";
    return false;
  }
  
  // Build Modbus RTU request (FC 0x03)
  uint8_t request[8];
  request[0] = slaveID;
  request[1] = 0x03;
  request[2] = (startAddr >> 8) & 0xFF;
  request[3] = startAddr & 0xFF;
  request[4] = (count >> 8) & 0xFF;
  request[5] = count & 0xFF;
  
  uint16_t crc = calculateCRC16(request, 6);
  request[6] = crc & 0xFF;
  request[7] = (crc >> 8) & 0xFF;
  
  uint8_t response[256];
  size_t responseLen = 0;
  
  if (!sendRequest(request, 8, response, responseLen)) {
    return false;
  }
  
  // Parse Modbus response
  if (responseLen < 5) {
    lastError = "Response too short: " + String(responseLen);
    return false;
  }
  
  if (response[0] != slaveID) {
    lastError = "Wrong slave ID: " + String(response[0]);
    return false;
  }
  
  if (response[1] & 0x80) {
    if (response[1] != 0x83 || responseLen != 5) {
      lastError = "Malformed Modbus exception response";
      return false;
    }
    const uint16_t exceptionCrc = (uint16_t)response[3] | ((uint16_t)response[4] << 8);
    if (calculateCRC16(response, 3) != exceptionCrc) {
      lastError = "Exception response CRC mismatch";
      return false;
    }
    lastError = "Modbus exception: " + String(response[2]);
    return false;
  }
  
  if (response[1] != 0x03) {
    lastError = "Wrong function code: " + String(response[1]);
    return false;
  }
  
  uint8_t byteCount = response[2];
  if (byteCount != count * 2) {
    lastError = "Unexpected byte count: " + String(byteCount) + " expected " + String(count * 2);
    return false;
  }
  
  const size_t expectedLen = 3 + (size_t)byteCount + 2;
  if (responseLen != expectedLen) {
    lastError = "Response length mismatch: " + String(responseLen) + " expected " + String(expectedLen);
    return false;
  }

  // Modbus RTU transmits CRC low byte first.
  uint16_t recvCRC = (uint16_t)response[responseLen - 2] | ((uint16_t)response[responseLen - 1] << 8);
  uint16_t calcCRC = calculateCRC16(response, responseLen - 2);
  if (recvCRC != calcCRC) {
    lastError = "CRC mismatch";
    return false;
  }
  
  // Extract register values (big-endian in Modbus)
  for (uint16_t i = 0; i < count; i++) {
    outBuffer[i] = (response[3 + i * 2] << 8) | response[4 + i * 2];
  }
  
  return true;
}

bool Rs485Transport::writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) {
  (void)startAddr;
  (void)values;
  (void)count;
  lastError = "WRITE BLOCKED: firmware write support is disabled pending exact-model confirmed profile";
  Serial.println("bool Rs485Transport: " + lastError);
  return false;
}

uint16_t Rs485Transport::calculateCRC16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int j = 0; j < 8; j++) {
      if (crc & 0x0001) {
        crc = (crc >> 1) ^ 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}