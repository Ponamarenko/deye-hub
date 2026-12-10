#include "SolarmanV5Transport.h"
#include <esp_task_wdt.h>

SolarmanV5Transport::SolarmanV5Transport(const String& ip, uint32_t sn, uint8_t slaveID)
  : inverterIP(ip), inverterSN(sn), slaveID(slaveID) {
}

SolarmanV5Transport::~SolarmanV5Transport() {
  disconnect();
}

bool SolarmanV5Transport::connect() {
  // Safety check: without an IP there is nothing to call. SN = 0 is allowed:
  // the header is sent with zeros and the serial is taken from the reply.
  if (inverterIP.isEmpty()) {
    lastError = "Inverter IP not configured";
    // Log once per minute to avoid flood
    static unsigned long lastLog = 0;
    if (millis() - lastLog >= 60000) {
      lastLog = millis();
      Serial.println("Solarman: connect skipped - inverter IP not configured");
      Serial.printf("  inverterIP='%s'\n", inverterIP.c_str());
    }
    connected = false;
    return false;
  }
  
  if (connected && tcpClient.connected()) {
    return true;
  }
  
  lastError = "";
  Serial.printf("Solarman: Connecting to %s:8899 (SN: %u)\n", inverterIP.c_str(), inverterSN);
  
  if (!tcpClient.connect(inverterIP.c_str(), 8899, timeoutMs)) {
    lastError = "TCP connection failed";
    Serial.println("Solarman: " + lastError);
    connected = false;
    return false;
  }
  
  // WiFiClient::setTimeout takes seconds, not milliseconds; round up so a
  // 1500 ms budget still yields a 2 s socket timeout.
  tcpClient.setTimeout(max((uint32_t)1, (timeoutMs + 999) / 1000));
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

  // Flush any stale data
  while (tcpClient.available()) tcpClient.read();

  uint8_t frame[256];
  const uint16_t payloadLen = 15 + mbLen;           // type(1)+sensor(2)+3 time(12)+modbus
  const uint16_t seq = sequenceNumber++;
  size_t i = 0;
  frame[i++] = FRAME_START;
  frame[i++] = payloadLen & 0xFF;
  frame[i++] = payloadLen >> 8;
  frame[i++] = CTRL_CODE_REQUEST & 0xFF;            // 0x10
  frame[i++] = CTRL_CODE_REQUEST >> 8;              // 0x45
  frame[i++] = seq & 0xFF;
  frame[i++] = seq >> 8;
  frame[i++] = inverterSN & 0xFF;
  frame[i++] = (inverterSN >> 8) & 0xFF;
  frame[i++] = (inverterSN >> 16) & 0xFF;
  frame[i++] = (inverterSN >> 24) & 0xFF;
  frame[i++] = 0x02;                                // frame type
  frame[i++] = 0x00; frame[i++] = 0x00;             // sensor type
  for (int k = 0; k < 12; k++) frame[i++] = 0x00;   // delivery/poweron/offset time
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

  // A timed-out Solarman request leaves the TCP stream ambiguous: its reply
  // may arrive late and be mistaken for the next Modbus request. Drop the
  // socket on every incomplete response; the next block reconnects cleanly.
  auto timeoutAndReset = [&]() -> bool {
    lastError = "Response timeout";
    connected = false;
    tcpClient.stop();
    return false;
  };

  uint8_t buf[300];
  while (true) {
    uint8_t b;
    do {
      if (!readN(&b, 1)) return timeoutAndReset();
    } while (b != FRAME_START);

    uint8_t h[10];                                   // len(2) ctrl(2) seq(2) sn(4)
    if (!readN(h, 10)) return timeoutAndReset();
    uint16_t plen = h[0] | (h[1] << 8);
    uint16_t ctrl = h[2] | (h[3] << 8);
    if (plen < 14 || plen + 2 > sizeof(buf)) continue;       // garbage, seek next start
    if (!readN(buf, plen + 2)) return timeoutAndReset();

    uint8_t sum = 0;
    for (int k = 0; k < 10; k++) sum += h[k];
    for (uint16_t k = 0; k < plen; k++) sum += buf[k];
    if (sum != buf[plen] || buf[plen + 1] != FRAME_END) { 
      lastError = "Bad checksum/end"; 
      continue; 
    }

    if (ctrl != CTRL_CODE_RESPONSE) continue;        // heartbeat and other frames
    // LSW5 (firmware 5406+) echoes only the first seq byte, and ignores it
    // completely while the logger SN is still unknown. TCP ordering plus the
    // checksum and Modbus CRC are enough to trust the frame, so a mismatch is
    // only logged: dropping it here made every read time out.
    if (h[4] != seqLow) {
      static uint8_t seqWarned = 0;
      if (seqWarned < 3) {
        seqWarned++;
        Serial.printf("Solarman: seq %u/%u (frame kept)\n", (unsigned)h[4],
                      (unsigned)seqLow);
      }
    }

    uint32_t sn = h[6] | (h[7] << 8) | (h[8] << 16) | ((uint32_t)h[9] << 24);
    if (inverterSN == 0 && sn != 0) {
      inverterSN = sn;
      serialLearned = true;
      Serial.printf("Solarman: learned logger SN %u from reply\n", (unsigned)sn);
    } else if (sn != inverterSN) {
      lastError = "Serial mismatch";
      return false;
    }

    size_t mbLen = plen - 14;                        // payload: type(1)+status(1)+3 time(12)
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
  
  // The LSW5 (fw 5406) answers the first request of a fresh TCP connection,
  // and any request it still has a cached block for, with a stale or
  // truncated frame. With SN = 0 every reply is junk. Retrying on the same
  // socket is cheap and self-healing: the first reply teaches us the logger
  // serial (see readResponse), the next one carries the real block.
  const uint16_t wanted = count * 2;
  for (uint8_t attempt = 0; attempt < 3; attempt++) {
    responseLen = 0;
    if (!sendFrame(request, 8, response, responseLen)) {
      if (!connected) return false;              // socket died: poller reconnects
      if (lastError == "Response timeout") return false;  // bus is silent, don't wait 3x
      continue;                                  // truncated/corrupt frame
    }

    if (responseLen < 5) {
      lastError = "Response too short";
      continue;
    }

    if (response[0] != slaveID) {
      lastError = "Wrong slave ID";
      continue;
    }

    if (response[1] & 0x80) {
      lastError = "Modbus exception: " + String(response[2]);
      return false;                              // the inverter rejected the read
    }

    if (response[1] != 0x03) {
      lastError = "Wrong function code";
      continue;
    }

    const uint8_t byteCount = response[2];
    if (byteCount < wanted) {
      lastError = "Unexpected byte count: " + String(byteCount);
      continue;                                  // short/odd block: ask again
    }
    if (byteCount != wanted) {
      // Wider cached block (e.g. 16 registers for a 1-register read): the block
      // starts at the requested address, so its first `count` values are the
      // answer. Taking it on this reply saves two exchanges per cycle; asking
      // again only repeated the same wide block. A block wider than 16
      // registers cannot be a cached answer and is not trusted.
      if (byteCount > 32) {
        lastError = "Unexpected byte count: " + String(byteCount);
        continue;
      }
      static uint8_t wideLogged = 0;
      if (wideLogged < 3) {
        wideLogged++;
        Serial.printf("Solarman: wide block %u bytes for %u requested (kept)\n",
                      (unsigned)byteCount, (unsigned)wanted);
      }
    }
    if (responseLen < (size_t)(3 + byteCount + 2)) {
      lastError = "Response too short";
      continue;
    }

    // Extract register values (big-endian in Modbus)
    for (uint16_t i = 0; i < count; i++) {
      outBuffer[i] = (response[3 + i * 2] << 8) | response[4 + i * 2];
    }
    lastError = "";                              // do not keep retry text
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