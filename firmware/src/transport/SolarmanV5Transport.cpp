#include "SolarmanV5Transport.h"

SolarmanV5Transport::SolarmanV5Transport(const String& ip, uint32_t sn, uint8_t slaveID)
  : inverterIP(ip), inverterSN(sn), slaveID(slaveID) {
}

SolarmanV5Transport::~SolarmanV5Transport() {
  disconnect();
}

bool SolarmanV5Transport::connect() {
  if (connected && tcpClient.connected()) {
    return true;
  }
  
  lastError = "";
  Serial.printf("Solarman: Connecting to %s:8899 (SN: %u)\n", inverterIP.c_str(), inverterSN);
  
  if (!tcpClient.connect(inverterIP.c_str(), 8899)) {
    lastError = "TCP connection failed";
    Serial.println("Solarman: " + lastError);
    return false;
  }
  
  tcpClient.setTimeout(timeoutMs);
  connected = true;
  Serial.println("Solarman: Connected");
  return true;
}

void SolarmanV5Transport::disconnect() {
  if (tcpClient.connected()) {
    tcpClient.stop();
    Serial.println("Solarman: Disconnected");
  }
  connected = false;
}

bool SolarmanV5Transport::sendFrame(const uint8_t* modbusFrame, size_t modbusLen, uint8_t* response, size_t& responseLen) {
  if (!connected || !tcpClient.connected()) {
    lastError = "Not connected";
    return false;
  }
  
  // Build Solarman V5 frame
  // Structure: [START][LEN_L][LEN_H][CTRL_L][CTRL_H][SEQ_L][SEQ_H][SN_0..3][FRAME_TYPE][DATA...][CHECKSUM][END]
  size_t frameLen = 10 + modbusLen + 2; // header + modbus + checksum + end
  uint8_t frame[256];
  
  frame[0] = FRAME_START;
  
  // Length (little endian) - length of data after length bytes
  uint16_t dataLen = modbusLen + 8; // ctrl + seq + sn + modbus
  frame[1] = dataLen & 0xFF;
  frame[2] = (dataLen >> 8) & 0xFF;
  
  // Control code (request)
  frame[3] = CTRL_CODE_REQUEST & 0xFF;
  frame[4] = (CTRL_CODE_REQUEST >> 8) & 0xFF;
  
  // Sequence number
  frame[5] = sequenceNumber & 0xFF;
  frame[6] = (sequenceNumber >> 8) & 0xFF;
  sequenceNumber++;
  
  // Serial Number (little endian)
  frame[7] = inverterSN & 0xFF;
  frame[8] = (inverterSN >> 8) & 0xFF;
  frame[9] = (inverterSN >> 16) & 0xFF;
  frame[10] = (inverterSN >> 24) & 0xFF;
  
  // Frame type / Sensor type / Timeout (simplified)
  frame[11] = 0x02; // Frame type: Modbus transparent
  
  // Modbus RTU frame
  memcpy(&frame[12], modbusFrame, modbusLen);
  
  // Calculate checksum (sum of all bytes from index 1 to end-2)
  uint8_t checksum = calculateChecksum(&frame[1], 11 + modbusLen);
  frame[12 + modbusLen] = checksum;
  
  // End byte
  frame[13 + modbusLen] = FRAME_END;
  
  size_t totalLen = 14 + modbusLen;
  
  // Send frame
  tcpClient.write(frame, totalLen);
  tcpClient.flush();
  
  // Read response
  return readResponse(response, 256, responseLen);
}

uint16_t SolarmanV5Transport::calculateCRC16(const uint8_t* data, size_t len) {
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

uint8_t SolarmanV5Transport::calculateChecksum(const uint8_t* data, size_t len) {
  uint8_t sum = 0;
  for (size_t i = 0; i < len; i++) {
    sum += data[i];
  }
  return sum;
}

bool SolarmanV5Transport::readResponse(uint8_t* buffer, size_t maxLen, size_t& actualLen) {
  uint32_t start = millis();
  size_t idx = 0;
  
  while (millis() - start < timeoutMs) {
    if (tcpClient.available()) {
      int b = tcpClient.read();
      if (b < 0) continue;
      
      if (idx == 0 && b != FRAME_START) {
        continue; // Wait for start byte
      }
      
      if (idx < maxLen) {
        buffer[idx++] = (uint8_t)b;
      }
      
      // Check if we have complete frame
      if (idx >= 14) { // Minimum frame size
        // Check end byte
        if (buffer[idx - 1] == FRAME_END) {
          actualLen = idx;
          
          // Verify checksum
          uint8_t calcChecksum = calculateChecksum(&buffer[1], idx - 3);
          if (calcChecksum != buffer[idx - 2]) {
            lastError = "Checksum mismatch";
            return false;
          }
          
          // Verify start byte
          if (buffer[0] != FRAME_START) {
            lastError = "Invalid start byte";
            return false;
          }
          
          // Extract Modbus response from frame
          // Response starts at index 12 (after header)
          size_t modbusLen = idx - 14; // total - header(13) - end(1)
          if (modbusLen > 0 && modbusLen < maxLen) {
            memmove(buffer, &buffer[12], modbusLen);
            actualLen = modbusLen;
          } else {
            actualLen = 0;
          }
          
          return true;
        }
      }
      
      if (idx >= maxLen - 1) {
        lastError = "Response buffer overflow";
        return false;
      }
    }
    
    delay(1);
  }
  
  lastError = "Response timeout";
  return false;
}

bool SolarmanV5Transport::readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters) {
  if (!connect()) return false;
  
  if (count > maxRegisters) {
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
  
  if (!sendFrame(request, 8, response, responseLen)) {
    return false;
  }
  
  // Parse Modbus response
  if (responseLen < 5) {
    lastError = "Response too short";
    return false;
  }
  
  if (response[0] != slaveID) {
    lastError = "Wrong slave ID";
    return false;
  }
  
  if (response[1] & 0x80) {
    lastError = "Modbus exception: " + String(response[2]);
    return false;
  }
  
  if (response[1] != 0x03) {
    lastError = "Wrong function code";
    return false;
  }
  
  uint8_t byteCount = response[2];
  if (byteCount != count * 2) {
    lastError = "Unexpected byte count: " + String(byteCount);
    return false;
  }
  
  // Extract register values (big-endian in Modbus)
  for (uint16_t i = 0; i < count; i++) {
    outBuffer[i] = (response[3 + i * 2] << 8) | response[4 + i * 2];
  }
  
  return true;
}

bool SolarmanV5Transport::writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) {
  if (!connect()) return false;
  
  if (count > 16) {
    lastError = "Too many registers to write";
    return false;
  }
  
  // Build Modbus RTU request (FC 0x10)
  uint8_t request[256];
  request[0] = slaveID;
  request[1] = 0x10;
  request[2] = (startAddr >> 8) & 0xFF;
  request[3] = startAddr & 0xFF;
  request[4] = (count >> 8) & 0xFF;
  request[5] = count & 0xFF;
  request[6] = count * 2; // Byte count
  
  for (uint16_t i = 0; i < count; i++) {
    request[7 + i * 2] = (values[i] >> 8) & 0xFF;
    request[8 + i * 2] = values[i] & 0xFF;
  }
  
  size_t requestLen = 7 + count * 2;
  uint16_t crc = calculateCRC16(request, requestLen);
  request[requestLen] = crc & 0xFF;
  request[requestLen + 1] = (crc >> 8) & 0xFF;
  requestLen += 2;
  
  uint8_t response[256];
  size_t responseLen = 0;
  
  if (!sendFrame(request, requestLen, response, responseLen)) {
    return false;
  }
  
  // Parse write response
  if (responseLen < 6) {
    lastError = "Write response too short";
    return false;
  }
  
  if (response[0] != slaveID || response[1] != 0x10) {
    lastError = "Invalid write response";
    return false;
  }
  
  uint16_t respAddr = (response[2] << 8) | response[3];
  uint16_t respCount = (response[4] << 8) | response[5];
  
  if (respAddr != startAddr || respCount != count) {
    lastError = "Write response address/count mismatch";
    return false;
  }
  
  return true;
}