#include "SolarmanV5Transport.h"
#include "TransportBudget.h"
#include "SolarmanFrameChecks.h"
#include "../include/RetryPolicy.h"
#include <esp_task_wdt.h>

// 1 = accept only the reply whose sequence byte matches the request just sent.
// 0 = old behaviour (any of the last 8 sequences is accepted).
#ifndef DEYE_STRICT_SEQ
#define DEYE_STRICT_SEQ 1
#endif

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

  tcpClient.stop();  // clean any failed/half-open client context before retrying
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
  statReconnects++;
  // Task A2: quiet interval — drain stale input for up to 300 ms / 2 KB so
  // the first request on this socket is not polluted by leftover bytes.
  drainAfterConnect();
  Serial.println("Solarman: Connected");
  return true;
}

void SolarmanV5Transport::disconnect() {
  if (tcpClient.connected()) {
    tcpClient.stop();
    Serial.println("Solarman: Disconnected");
  }
  connected = false;
  consecutiveTimeouts = 0;
}

void SolarmanV5Transport::drainStaleInput() {
  // Bounded stale-data flush: the logger may stream junk or the socket may
  // report bytes that read back as errors; an unbounded
  // `while (available()) read();` can spin here forever (tight loop, no
  // yield, no watchdog feed) and wedge the board until a power cycle.
  uint8_t buf[128];
  size_t drained = 0;
  const uint32_t start = millis();
  while (drained < 2048 && millis() - start < 20) {
    const int avail = tcpClient.available();
    if (avail <= 0) break;
    const int want = avail > (int)sizeof(buf) ? (int)sizeof(buf) : avail;
    const int got = tcpClient.read(buf, want);
    if (got <= 0) break;
    drained += (size_t)got;
    esp_task_wdt_reset();
  }
}

// Task A2: bounded drain right after connect (300 ms / 2 KB max).
void SolarmanV5Transport::drainAfterConnect() {
  uint8_t buf[128];
  size_t drained = 0;
  const uint32_t start = millis();
  while (drained < 2048 && millis() - start < 300) {
    const int avail = tcpClient.available();
    if (avail <= 0) break;
    const int want = avail > (int)sizeof(buf) ? (int)sizeof(buf) : avail;
    const int got = tcpClient.read(buf, want);
    if (got <= 0) break;
    drained += (size_t)got;
    esp_task_wdt_reset();
  }
  statDrainedBytesAfterConnect += drained;
  if (drained) Serial.printf("Solarman: drained %u bytes after connect\n", (unsigned)drained);
}

bool SolarmanV5Transport::sendFrame(const uint8_t* mb, size_t mbLen, uint8_t* response, size_t& responseLen, uint32_t responseTimeoutMs, bool* responseWasRaw) {
  if (!connected || !tcpClient.connected()) { 
    lastError = "Not connected"; 
    connected = false; 
    return false; 
  }
  if (mbLen > 200) { 
    lastError = "Modbus frame too long"; 
    return false; 
  }

  // Flush any stale data (bounded: see drainStaleInput)
  drainStaleInput();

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
  return readResponse(seq & 0xFF, response, 256, responseLen, responseTimeoutMs, responseWasRaw);
}

bool SolarmanV5Transport::sendRawFrame(const uint8_t* mb, size_t mbLen, uint8_t* response,
                                       size_t& responseLen, uint32_t responseTimeoutMs,
                                       bool* responseWasRaw) {
  if (!connected || !tcpClient.connected()) {
    lastError = "Not connected";
    connected = false;
    return false;
  }
  if (!mb || mbLen < 4 || mbLen > 200) {
    lastError = "Invalid raw Modbus request";
    return false;
  }
  drainStaleInput();
  if (tcpClient.write(mb, mbLen) != mbLen) {
    lastError = "TCP raw Modbus write failed";
    connected = tcpClient.connected();
    return false;
  }
  tcpClient.flush();
  return readResponse(0, response, 256, responseLen, responseTimeoutMs, responseWasRaw);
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

bool SolarmanV5Transport::readResponse(uint8_t seqLow, uint8_t* out, size_t maxLen,
                                         size_t& outLen, uint32_t responseTimeoutMs,
                                         bool* responseWasRaw) {
  const uint32_t budgetMs = responseTimeoutMs ? responseTimeoutMs : timeoutMs;
  const uint32_t start = millis();
  size_t totalBytesRead = 0;
  if (responseWasRaw) *responseWasRaw = false;
  auto readN = [&](uint8_t* dst, size_t n) -> bool {
    size_t got = 0;
    while (got < n) {
      if (millis() - start >= budgetMs) return false;
      if (cycleDeadlineMs && (int32_t)(millis() - cycleDeadlineMs) >= 0) return false;
      const int available = tcpClient.available();
      if (available > 0) {
        const int read = tcpClient.read(dst + got, min((size_t)available, n - got));
        if (read > 0) { got += (size_t)read; totalBytesRead += (size_t)read; }
        else vTaskDelay(pdMS_TO_TICKS(1));  // never busy-spin on a wedged socket
      } else {
        if (!tcpClient.connected()) return false;
        esp_task_wdt_reset();
        vTaskDelay(1);
      }
    }
    return true;
  };
  auto noteReplyForStale = [&](bool stale) {
    staleWindow[staleWindowIdx] = stale ? 1 : 0;
    staleWindowIdx = (staleWindowIdx + 1) % 20;
    if (staleWindowCount < 20) staleWindowCount++;
    if (staleWindowCount == 20 && !staleWarned) {
      uint8_t staleCount = 0;
      for (uint8_t i = 0; i < 20; i++) staleCount += staleWindow[i] ? 1 : 0;
      if (staleCount > 10) {
        staleWarned = true;
        Serial.printf("Solarman: WARNING >50%% stale replies in last 20 (%u/20)\n", (unsigned)staleCount);
      }
    }
  };
  auto timeoutAndReset = [&]() -> bool {
    statTimeouts++;
    consecutiveTimeouts++;
    lastError = "Response timeout after " + String((unsigned)totalBytesRead) + " bytes";
    Serial.printf("Solarman: %s\n", lastError.c_str());
    connected = tcpClient.connected();
    // 0 bytes = silent/dead peer: close now so the next request reconnects.
    // Timeouts with partial bytes are tolerated, but 3 consecutive timeouts of
    // any type close the socket as well (never close on every timeout).
    if (totalBytesRead == 0 || consecutiveTimeouts >= 3) {
      if (totalBytesRead == 0 && tcpClient.connected()) lastError += " (closing connection)";
      else if (consecutiveTimeouts >= 3) lastError += " (3 consecutive timeouts, closing connection)";
      disconnect();
    }
    return false;
  };

  uint8_t buf[300];
  while (true) {
    uint8_t first = 0;
    if (!readN(&first, 1)) return timeoutAndReset();

    // Some LSW5_32_5406 revisions expose plain Modbus RTU on TCP/8899.
    // Accept only a complete FC03/exception frame with a valid RTU CRC.
    if (first != FRAME_START) {
      if (first != slaveID) continue;
      uint8_t prefix[2];
      if (!readN(prefix, sizeof(prefix))) return timeoutAndReset();
      size_t remaining = 0;
      if (prefix[0] == 0x03) {
        const uint8_t byteCount = prefix[1];
        if (byteCount == 0 || (byteCount & 1) || byteCount > maxLen - 5) {
          lastError = "Bad raw Modbus byte count";
          continue;
        }
        remaining = (size_t)byteCount + 2;
      } else if (prefix[0] == 0x83) {
        remaining = 2;
      } else {
        continue;
      }
      uint8_t raw[260];
      raw[0] = first; raw[1] = prefix[0]; raw[2] = prefix[1];
      if (remaining + 3 > sizeof(raw)) {
        lastError = "Raw Modbus response too long";
        continue;
      }
      if (!readN(raw + 3, remaining)) return timeoutAndReset();
      const size_t rawLength = remaining + 3;
      if (!solarman::validModbusReadResponse(raw, rawLength, slaveID, maxLen - 5)) {
        lastError = "Bad raw Modbus CRC/frame";
        continue;
      }
      memcpy(out, raw, rawLength);
      outLen = rawLength;
      if (responseWasRaw) *responseWasRaw = true;
      lastError = "";
      static bool rawLogged = false;
      if (!rawLogged) {
        rawLogged = true;
        Serial.println("Solarman: logger uses raw Modbus RTU framing on TCP/8899");
      }
      return true;
    }

    uint8_t h[10];  // len(2) ctrl(2) seq(2) logger SN(4)
    if (!readN(h, sizeof(h))) return timeoutAndReset();
    const uint16_t declaredLength = h[0] | (static_cast<uint16_t>(h[1]) << 8);
    const uint16_t ctrl = h[2] | (static_cast<uint16_t>(h[3]) << 8);
    if (declaredLength < 13 || declaredLength + 3 > sizeof(buf)) continue;

    // LSW5 5406 may report payload length one byte above/below the actual.
    // Test the three legal boundaries incrementally to avoid consuming the
    // first byte of the following TCP frame.
    size_t received = 0;
    size_t payloadLength = 0;
    bool validFrame = false;
    for (int delta = -1; delta <= 1; ++delta) {
      const int candidate = static_cast<int>(declaredLength) + delta;
      if (candidate < 14 || candidate + 2 > static_cast<int>(sizeof(buf))) continue;
      while (received < static_cast<size_t>(candidate + 2)) {
        if (!readN(buf + received, 1)) return timeoutAndReset();
        ++received;
      }
      if (solarman::v5PayloadLengthMatches(declaredLength, (size_t)candidate) &&
          solarman::validV5Trailer(h, buf, (size_t)candidate)) {
        payloadLength = (size_t)candidate;
        validFrame = true;
        break;
      }
    }
    if (!validFrame) {
      statBadReplies++;
      lastError = "Bad V5 checksum/length/end";
      continue;
    }
    if (ctrl != CTRL_CODE_RESPONSE) continue;

    // Strict sequence checking (DEYE_STRICT_SEQ=1): accept only the reply
    // whose sequence byte matches the request just sent (seqLow, including 0).
    // The old "any of last 8 sequences" acceptance branch is removed and
    // strict mode is never auto-disabled.
    const uint8_t expectedSeq = seqLow;
    const uint8_t gotSeq = h[4] & 0xFF;
    if (gotSeq != expectedSeq) {
      statLateDropped++;
      statStaleReplies++;
      const uint8_t distance = (expectedSeq - gotSeq) & 0xFF;
      statStaleDistanceLast = distance;
      const uint32_t ageMs = millis() - start;
      if (ageMs > statLateReplyMaxMs) statLateReplyMaxMs = ageMs;
      noteReplyForStale(true);
      if (statStaleLogs < 10) {
        statStaleLogs++;
        Serial.printf("Solarman: stale reply dropped (expected=%u got=%u distance=%u age_ms=%lu)\n",
                      expectedSeq, gotSeq, distance, (unsigned long)ageMs);
      }
      continue;
    }

    const uint32_t sn = h[6] | (static_cast<uint32_t>(h[7]) << 8) |
                        (static_cast<uint32_t>(h[8]) << 16) |
                        (static_cast<uint32_t>(h[9]) << 24);

    // Wrong logger serial: never use this frame as data. With a configured SN
    // only frames from that logger are accepted; SN learning (SN=0) is below.
    if (inverterSN != 0 && sn != inverterSN) {
      statWrongSerial++;
      statBadReplies++;
      lastError = "Serial mismatch";
      if (statWrongSerial <= 10) {
        Serial.printf("Solarman: wrong serial dropped (configured=%u received=%u)\n",
                      (unsigned)inverterSN, (unsigned)sn);
      }
      continue;
    }

    // SN adoption protection: require 3 consecutive frames with same SN
    if (sn != 0) {
      if (pendingSN == sn) {
        pendingSNCount++;
        if (pendingSNCount >= 3) {
          // Confirmed: 3 consecutive frames with same SN
          if (inverterSN == 0) {
            inverterSN = sn;
            serialLearned = true;
            Serial.printf("Solarman: learned logger SN %u from reply (confirmed 3x)\n", (unsigned)sn);
          } else if (sn != inverterSN) {
            // Serial mismatch - log but don't adopt immediately
            Serial.printf("Solarman: serial mismatch: configured=%u, received=%u (confirmed 3x), keeping current\n",
                          (unsigned)inverterSN, (unsigned)sn);
          }
          pendingSN = 0;
          pendingSNCount = 0;
        }
      } else {
        // New SN seen, start counting
        pendingSN = sn;
        pendingSNCount = 1;
      }
    }

    const size_t modbusLength = payloadLength - 14;
    if (modbusLength < 5 || modbusLength > maxLen) {
      lastError = "Bad modbus length";
      return false;
    }
    const uint16_t crc = calculateCRC16(&buf[14], modbusLength - 2);
    const uint16_t receivedCrc =
        buf[14 + modbusLength - 2] |
        (static_cast<uint16_t>(buf[14 + modbusLength - 1]) << 8);
    if (crc != receivedCrc) {
      lastError = "Modbus CRC error";
      return false;
    }
    memcpy(out, &buf[14], modbusLength);
    outLen = modbusLength;
    consecutiveTimeouts = 0;
    noteReplyForStale(false);
    lastError = "";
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
  uint8_t consecutiveTimeouts = 0;
  bool reconnectPending = false;
  for (uint8_t attempt = 0; attempt < 5; attempt++) {
    if (reconnectPending) {
      // Task A1: first timeout on this socket -> close, wait 1000 ms, reconnect,
      // retry exactly once on a fresh connection.
      Serial.println("Solarman: timeout — reconnecting on fresh socket before retry");
      disconnect();
      vTaskDelay(pdMS_TO_TICKS(kReconnectCooldownMs));
      esp_task_wdt_reset();
      if (!connect()) {
        lastError = "Reconnect after timeout failed";
        return false;
      }
      reconnectPending = false;
      esp_task_wdt_reset();
    }
    if (cycleDeadlineMs && (int32_t)(millis() - cycleDeadlineMs) >= 0) {
      lastError = "Poll cycle limit reached";
      return false;
    }
    uint32_t remainingMs = timeoutMs;
    if (cycleDeadlineMs) {
      const uint32_t left = (int32_t)(cycleDeadlineMs - millis()) > 0 ? cycleDeadlineMs - millis() : 0;
      if (left < remainingMs) remainingMs = left;
      if (remainingMs == 0) { lastError = "Poll cycle limit reached"; return false; }
    }
    responseLen = 0;
    bool responseWasRaw = false;
    bool received = false;
    const uint32_t attemptStartMs = millis();

    // Auto-initialize wireMode to V5 if inverterSN is known and port is 8899 (LSW5 always speaks V5)
    if (wireMode == WireMode::UNKNOWN && inverterSN != 0) {
      wireMode = WireMode::SOLARMAN_V5;
    }

    if (wireMode == WireMode::RAW_MODBUS) {
      received = sendRawFrame(request, 8, response, responseLen, remainingMs, &responseWasRaw);
    } else {
      // Raw Modbus fallback is only allowed while framing is UNKNOWN.
      const uint32_t v5Budget = (wireMode == WireMode::UNKNOWN)
          ? min(v5BudgetMs(remainingMs), remainingMs)
          : remainingMs;
      received = sendFrame(request, 8, response, responseLen, v5Budget, &responseWasRaw);
      if (!received && wireMode == WireMode::UNKNOWN && connected &&
          lastError != "Serial mismatch" && remainingMs > v5Budget) {
        const uint32_t rawBudget = min(rawBudgetMs(remainingMs), remainingMs - v5Budget);
        Serial.println("Solarman: V5 response absent; trying raw Modbus RTU on the same logger socket");
        received = sendRawFrame(request, 8, response, responseLen, rawBudget, &responseWasRaw);
      }
    }
    if (!received) {
      const bool isTimeout = lastError.indexOf("timeout") >= 0;
      consecutiveTimeouts += isTimeout ? 1 : 0;
      if (isTimeout && consecutiveTimeouts == 1) {
        // Task A1: first timeout — do not retry on same socket. Mark for
        // reconnect+retry on the next iteration.
        reconnectPending = true;
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(50));
        esp_task_wdt_reset();
        continue;
      }
      // Any other error, or a second timeout: give up this block.
      if (!connected || wireMode == WireMode::UNKNOWN) {
        if (lastError.indexOf("timeout after 0 bytes") >= 0) disconnect();
      }
      return false;
    }
    consecutiveTimeouts = 0;  // successful reply resets timeout streak
    wireMode = responseWasRaw ? WireMode::RAW_MODBUS : WireMode::SOLARMAN_V5;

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
    { const uint32_t rtt = millis() - attemptStartMs; statRttSumMs += rtt; statRttCount++;
      if (rtt > statRttMaxMs) statRttMaxMs = rtt;
      if (rtt > 2000) Serial.printf("Solarman: slow reply %u ms addr=0x%04X\n", (unsigned)rtt, startAddr); }
    lastError = "";                              // do not keep retry text
    return true;
  }

  if (lastError.indexOf("timeout after 0 bytes") >= 0) disconnect();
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