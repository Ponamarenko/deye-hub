#include "SolarmanV5Transport.h"
#include <esp_task_wdt.h>

SolarmanV5Transport::SolarmanV5Transport(const String& ip, uint32_t sn, uint8_t slaveID)
  : inverterIP(ip), inverterSN(sn), slaveID(slaveID) {
}

SolarmanV5Transport::~SolarmanV5Transport() {
  disconnect();
}

void SolarmanV5Transport::drainSocket(uint32_t pauseMs) {
  uint32_t start = millis();
  while (millis() - start < pauseMs) {
    while (tcpClient.available()) {
      tcpClient.read();
      start = millis(); // reset pause timer on any data
    }
    if (!tcpClient.connected()) break;
    esp_task_wdt_reset();
    vTaskDelay(1);
  }
}

void SolarmanV5Transport::logFailure(uint16_t addr, uint16_t count, size_t bytesReceived, uint32_t elapsedMs, int attempt) {
  Serial.printf("Solarman: READ_FAIL addr=0x%04X count=%u got=%u ms=%lu attempt=%d err=%s\n",
                addr, count, bytesReceived, elapsedMs, attempt, lastError.c_str());
}

bool SolarmanV5Transport::connect() {
  if (inverterIP.isEmpty() || inverterSN == 0) {
    lastError = "IP/SN not configured";
    static unsigned long lastLog = 0;
    if (millis() - lastLog >= 60000) {
      lastLog = millis();
      Serial.println("Solarman: connect skipped - inverterIP or SN not configured");
      Serial.printf("  inverterIP='%s', inverterSN=%u\n", inverterIP.c_str(), inverterSN);
    }
    connected = false;
    return false;
  }
  
  if (connected && tcpClient.connected()) {
    return true;
  }
  
  lastError = "";
  Serial.printf("Solarman: Connecting to %s:8899 (SN: %u)\n", inverterIP.c_str(), inverterSN);
  
  if (!tcpClient.connect(inverterIP.c_str(), 8899)) {
    lastError = "TCP connection failed";
    Serial.println("Solarman: " + lastError);
    connected = false;
    return false;
  }
  
  tcpClient.setTimeout(timeoutMs / 1000);
  connected = true;
  consecutiveFailures = 0;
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

bool SolarmanV5Transport::sendFrame(const uint8_t* mb, size_t mbLen, uint8_t* response, size_t& responseLen) {
  if (!connected || !tcpClient.connected()) { 
    lastError = "Not connected"; 
    connected = false; 
    return false; 
  }
  if (mbLen > 200) { 
    lastError = "Modbus frame too long"; 
    return false; 
  }

  uint8_t frame[256];
  const uint16_t payloadLen = 15 + mbLen;
  const uint16_t seq = sequenceNumber++;
  size_t i = 0;
  frame[i++] = FRAME_START;
  frame[i++] = payloadLen & 0xFF;
  frame[i++] = payloadLen >> 8;
  frame[i++] = CTRL_CODE_REQUEST & 0xFF;
  frame[i++] = CTRL_CODE_REQUEST >> 8;
  frame[i++] = seq & 0xFF;
  frame[i++] = seq >> 8;
  frame[i++] = inverterSN & 0xFF;
  frame[i++] = (inverterSN >> 8) & 0xFF;
  frame[i++] = (inverterSN >> 16) & 0xFF;
  frame[i++] = (inverterSN >> 24) & 0xFF;
  frame[i++] = 0x02;
  frame[i++] = 0x00; frame[i++] = 0x00;
  for (int k = 0; k < 12; k++) frame[i++] = 0x00;
  memcpy(&frame[i], mb, mbLen); i += mbLen;
  frame[i] = calculateChecksum(&frame[1], i - 1); i++;
  frame[i++] = FRAME_END;

  if (tcpClient.write(frame, i) != i) { 
    lastError = "TCP write failed"; 
    connected = false; 
    return false; 
  }
  tcpClient.flush();
  return readResponse(seq & 0xFF, response, 256, responseLen);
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

bool SolarmanV5Transport::readResponse(uint8_t seqLow, uint8_t* out, size_t maxLen, size_t& outLen) {
  const uint32_t start = millis();
  auto readN = [&](uint8_t* dst, size_t n) -> bool {
    size_t got = 0;
    while (got < n) {
      if (millis() - start >= timeoutMs) return false;
      int a = tcpClient.available();
      if (a > 0) {
        int r = tcpClient.read(dst + got, min((size_t)a, n - got));
        if (r > 0) got += r;
      } else {
        if (!tcpClient.connected()) return false;
        esp_task_wdt_reset();
        vTaskDelay(1);
      }
    }
    return true;
  };

  uint8_t buf[300];
  while (true) {
    uint8_t b;
    do { 
      if (!readN(&b, 1)) { 
        lastError = "Response timeout"; 
        return false; 
      } 
    } while (b != FRAME_START);

    uint8_t h[10];
    if (!readN(h, 10)) { 
      lastError = "Response timeout"; 
      return false; 
    }
    uint16_t plen = h[0] | (h[1] << 8);
    uint16_t ctrl = h[2] | (h[3] << 8);
    if (plen < 14 || plen + 2 > sizeof(buf)) continue;
    if (!readN(buf, plen + 2)) { 
      lastError = "Response timeout"; 
      return false; 
    }

    uint8_t sum = 0;
    for (int k = 0; k < 10; k++) sum += h[k];
    for (uint16_t k = 0; k < plen; k++) sum += buf[k];
    if (sum != buf[plen] || buf[plen + 1] != FRAME_END) { 
      lastError = "Bad checksum/end"; 
      continue; 
    }

    if (ctrl != CTRL_CODE_RESPONSE) continue;
    if (h[4] != seqLow) continue;

    uint32_t sn = h[6] | (h[7] << 8) | (h[8] << 16) | ((uint32_t)h[9] << 24);
    if (sn != inverterSN) { 
      lastError = "Serial mismatch"; 
      return false; 
    }

    size_t mbLen = plen - 14;
    if (mbLen < 5 || mbLen > maxLen) { 
      lastError = "Bad modbus length"; 
      return false; 
    }
    uint16_t crc = calculateCRC16(&buf[14], mbLen - 2);
    uint16_t rx  = buf[14 + mbLen - 2] | (buf[14 + mbLen - 1] << 8);
    if (crc != rx) { 
      lastError = "Modbus CRC error"; 
      return false; 
    }

    memcpy(out, &buf[14], mbLen);
    outLen = mbLen;
    return true;
  }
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
  
  // Rate limiting: ensure minimum interval between requests
  uint32_t now = millis();
  if (now - lastRequestMs < MIN_REQUEST_INTERVAL_MS) {
    vTaskDelay(pdMS_TO_TICKS(MIN_REQUEST_INTERVAL_MS - (now - lastRequestMs)));
  }
  lastRequestMs = millis();
  
  // Retry loop with desync handling
  for (int attempt = 1; attempt <= MAX_RETRIES; attempt++) {
    // (a) Before each request, drain any stale data
    while (tcpClient.available()) tcpClient.read();
    
    if (!sendFrame(request, 8, response, responseLen)) {
      uint32_t elapsed = millis() - lastRequestMs;
      logFailure(startAddr, count, 0, elapsed, attempt);
      
      // (b) On anomaly: wait 700ms, then drain socket for 200ms pause
      if (attempt < MAX_RETRIES) {
        vTaskDelay(pdMS_TO_TICKS(POST_ANOMALY_WAIT_MS));
        drainSocket(DRAIN_PAUSE_MS);
        continue;
      }
      
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        Serial.println("Solarman: 3 consecutive failures, forcing reconnect");
        disconnect();
      }
      return false;
    }
    
    // Parse Modbus response
    if (responseLen < 5) {
      lastError = "Response too short";
      logFailure(startAddr, count, responseLen, millis() - lastRequestMs, attempt);
      
      if (attempt < MAX_RETRIES) {
        vTaskDelay(pdMS_TO_TICKS(POST_ANOMALY_WAIT_MS));
        drainSocket(DRAIN_PAUSE_MS);
        continue;
      }
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        Serial.println("Solarman: 3 consecutive failures, forcing reconnect");
        disconnect();
      }
      return false;
    }
    
    if (response[0] != slaveID) {
      lastError = "Wrong slave ID";
      logFailure(startAddr, count, responseLen, millis() - lastRequestMs, attempt);
      
      if (attempt < MAX_RETRIES) {
        vTaskDelay(pdMS_TO_TICKS(POST_ANOMALY_WAIT_MS));
        drainSocket(DRAIN_PAUSE_MS);
        continue;
      }
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        disconnect();
      }
      return false;
    }
    
    if (response[1] & 0x80) {
      lastError = "Modbus exception: " + String(response[2]);
      logFailure(startAddr, count, responseLen, millis() - lastRequestMs, attempt);
      
      if (attempt < MAX_RETRIES) {
        vTaskDelay(pdMS_TO_TICKS(POST_ANOMALY_WAIT_MS));
        drainSocket(DRAIN_PAUSE_MS);
        continue;
      }
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        disconnect();
      }
      return false;
    }
    
    if (response[1] != 0x03) {
      lastError = "Wrong function code";
      logFailure(startAddr, count, responseLen, millis() - lastRequestMs, attempt);
      
      if (attempt < MAX_RETRIES) {
        vTaskDelay(pdMS_TO_TICKS(POST_ANOMALY_WAIT_MS));
        drainSocket(DRAIN_PAUSE_MS);
        continue;
      }
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        disconnect();
      }
      return false;
    }
    
    uint8_t byteCount = response[2];
    if (byteCount != count * 2) {
      lastError = "Unexpected byte count: " + String(byteCount);
      logFailure(startAddr, count, responseLen, millis() - lastRequestMs, attempt);
      
      if (attempt < MAX_RETRIES) {
        vTaskDelay(pdMS_TO_TICKS(POST_ANOMALY_WAIT_MS));
        drainSocket(DRAIN_PAUSE_MS);
        continue;
      }
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        disconnect();
      }
      return false;
    }
    
    // Extract register values (big-endian in Modbus)
    for (uint16_t i = 0; i < count; i++) {
      outBuffer[i] = (response[3 + i * 2] << 8) | response[4 + i * 2];
    }
    
    // Success
    consecutiveFailures = 0;
    return true;
  }
  
  return false;
}

bool SolarmanV5Transport::writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) {
  if (readOnly) {
    lastError = "WRITE BLOCKED (read_only)";
    Serial.println("SolarmanV5Transport: WRITE BLOCKED (read_only)");
    return false;
  }
  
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
  
  // Rate limiting
  uint32_t now = millis();
  if (now - lastRequestMs < MIN_REQUEST_INTERVAL_MS) {
    vTaskDelay(pdMS_TO_TICKS(MIN_REQUEST_INTERVAL_MS - (now - lastRequestMs)));
  }
  lastRequestMs = millis();
  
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