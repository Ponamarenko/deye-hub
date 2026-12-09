#include "BleWibleTransport.h"
#include <ctype.h>
#include <string.h>

BleWibleTransport* BleWibleTransport::activeInstance = nullptr;

BleWibleTransport::BleWibleTransport(const String& mac, const String& name, bool keepConnected)
  : targetMac(mac), targetName(name), keepConnected(keepConnected) {
  responseSemaphore = xSemaphoreCreateBinary();
}

BleWibleTransport::~BleWibleTransport() {
  disconnect();
  if (responseSemaphore) {
    vSemaphoreDelete(responseSemaphore);
  }
}

bool BleWibleTransport::connect() {
  if (connected && client && client->isConnected()) {
    return true;
  }
  
  lastError = "";
  portENTER_CRITICAL(&responseMux);
  responseLength = 0;
  responseBuffer[0] = '\0';
  expectedResponseLen = 0;
  responseComplete = false;
  portEXIT_CRITICAL(&responseMux);
  
  Serial.printf("BLE: Connecting to %s (%s)\n", targetName.c_str(), targetMac.c_str());
  
  // Initialize NimBLE if not already done
  if (NimBLEDevice::getInitialized()) {
    NimBLEDevice::deinit();
  }
  NimBLEDevice::init("DeyeHub");
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);
  NimBLEDevice::setSecurityAuth(false, false, false);
  
  client = NimBLEDevice::createClient();
  client->setConnectTimeout(255); // Max value for uint8_t (seconds)
  
  // Try to connect by MAC address
  if (!client->connect(targetMac.c_str())) {
    lastError = "Failed to connect to BLE device";
    Serial.println("BLE: " + lastError);
    return false;
  }
  
  Serial.println("BLE: Connected, discovering services...");
  
  if (!discoverServices()) {
    disconnect();
    return false;
  }
  
  activeInstance = this;
  if (notifyChar) {
    if (!notifyChar->subscribe(true, notifyCallback)) {
      lastError = "Failed to subscribe to BLE notifications";
      disconnect();
      return false;
    }
    Serial.println("BLE: Subscribed to notifications");
  }
  
  // Perform handshake
  String response;
  if (!sendATCommand("AT+DTYPE", response)) {
    lastError = "Handshake failed";
    Serial.println("BLE: " + lastError);
    disconnect();
    return false;
  }
  
  Serial.printf("BLE: Handshake OK: %s\n", response.c_str());
  
  connected = true;
  return true;
}

bool BleWibleTransport::discoverServices() {
  // Try primary service (0x0922)
  NimBLERemoteService* service = client->getService(SERVICE_UUID_1);
  if (service) {
    writeChar = service->getCharacteristic(WRITE_UUID_1);
    notifyChar = service->getCharacteristic(NOTIFY_UUID_1);
    if (writeChar && notifyChar) {
      Serial.println("BLE: Found primary service (0x0922)");
      return true;
    }
  }
  
  // Try alternative service (0xFEE7) for AP_* loggers
  service = client->getService(SERVICE_UUID_2);
  if (service) {
    writeChar = service->getCharacteristic(WRITE_UUID_2);
    notifyChar = service->getCharacteristic(NOTIFY_UUID_2);
    if (writeChar && notifyChar) {
      Serial.println("BLE: Found alternative service (0xFEE7)");
      return true;
    }
  }
  
  lastError = "Required BLE services/characteristics not found";
  return false;
}

void BleWibleTransport::notifyCallback(NimBLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool isNotify) {
  (void)chr; (void)isNotify;
  BleWibleTransport* self = activeInstance;
  if (!self || !data || len == 0) return;
  bool signal = false;
  portENTER_CRITICAL(&self->responseMux);
  if (!self->responseComplete) {
    for (size_t i = 0; i < len; ++i) {
      if (self->responseLength + 1 >= RESPONSE_BUFFER_SIZE) {
        self->responseOverflow = true;
        self->responseComplete = true;
        signal = true;
        break;
      }
      self->responseBuffer[self->responseLength++] = (char)data[i];
    }
    self->responseBuffer[self->responseLength] = '\0';
    if (!self->responseComplete) {
      const char* marker = strstr(self->responseBuffer, "+ok=");
      if (self->expectedResponseLen > 0 && marker) {
        const size_t hexStart = (size_t)(marker - self->responseBuffer) + 4;
        size_t hexCount = 0;
        while (hexStart + hexCount < self->responseLength &&
               isxdigit((unsigned char)self->responseBuffer[hexStart + hexCount])) ++hexCount;
        const size_t required = self->expectedResponseLen * 2;
        const bool exceptionFrame = hexCount >= 4 &&
          (self->responseBuffer[hexStart + 2] == '8' || self->responseBuffer[hexStart + 2] == '9');
        if (hexCount >= required || (exceptionFrame && hexCount >= 10)) {
          self->responseComplete = true;
          signal = true;
        }
      } else if (self->expectedResponseLen == 0) {
        for (size_t i = 0; i < self->responseLength; ++i) {
          if (self->responseBuffer[i] == '\n') {
            self->responseComplete = true;
            signal = true;
            break;
          }
        }
      }
    }
  }
  portEXIT_CRITICAL(&self->responseMux);
  if (signal && self->responseSemaphore) xSemaphoreGive(self->responseSemaphore);
}

bool BleWibleTransport::sendATCommand(const String& cmd, String& response, uint32_t timeoutMs, size_t expectedBinaryResponseLen) {
  if (!writeChar || !responseSemaphore) {
    lastError = "BLE characteristics/semaphore not available";
    return false;
  }
  String fullCmd = cmd + "\n";
  while (xSemaphoreTake(responseSemaphore, 0) == pdTRUE) {}
  portENTER_CRITICAL(&responseMux);
  responseLength = 0;
  responseBuffer[0] = '\0';
  expectedResponseLen = expectedBinaryResponseLen;
  responseComplete = false;
  responseOverflow = false;
  portEXIT_CRITICAL(&responseMux);
  if (!writeChar->writeValue((uint8_t*)fullCmd.c_str(), fullCmd.length(), false)) {
    lastError = "Failed to write AT command";
    return false;
  }
  if (!waitForResponse(timeoutMs)) {
    lastError = "Timeout waiting for fragmented BLE response";
    return false;
  }
  char localResponse[RESPONSE_BUFFER_SIZE];
  bool overflowed = false;
  portENTER_CRITICAL(&responseMux);
  memcpy(localResponse, responseBuffer, responseLength + 1);
  overflowed = responseOverflow;
  portEXIT_CRITICAL(&responseMux);
  if (overflowed) {
    lastError = "BLE response buffer overflow";
    return false;
  }
  response = String(localResponse);
  return true;
}

bool BleWibleTransport::waitForResponse(uint32_t timeoutMs) {
  if (!responseSemaphore) return false;
  return xSemaphoreTake(responseSemaphore, pdMS_TO_TICKS(timeoutMs)) == pdTRUE;
}

bool BleWibleTransport::sendModbusFrame(const uint8_t* frame, size_t frameLen, uint8_t* response, size_t& responseLen) {
  String hexFrame;
  hexFrame.reserve(frameLen * 2);
  for (size_t i = 0; i < frameLen; ++i) {
    char byteText[3];
    snprintf(byteText, sizeof(byteText), "%02X", frame[i]);
    hexFrame += byteText;
  }
  const String cmd = "AT+INVDATA=" + String(frameLen) + "," + hexFrame;
  size_t expectedBytes = 0;
  if (frameLen >= 6 && frame[1] == 0x03) {
    const uint16_t count = ((uint16_t)frame[4] << 8) | frame[5];
    expectedBytes = 5 + (size_t)count * 2;
  } else if (frameLen >= 6 && frame[1] == 0x10) {
    expectedBytes = 8;
  } else {
    lastError = "Unsupported Modbus request frame";
    return false;
  }
  String responseText;
  if (!sendATCommand(cmd, responseText, timeoutMs, expectedBytes)) return false;
  const int marker = responseText.indexOf("+ok=");
  if (marker < 0) {
    lastError = "Invalid WiBLE response prefix";
    return false;
  }
  String hexReply = responseText.substring(marker + 4);
  hexReply.trim();
  size_t hexLength = 0;
  while (hexLength < hexReply.length() && isxdigit((unsigned char)hexReply[hexLength])) ++hexLength;
  if (hexLength < 10 || (hexLength & 1) != 0) {
    lastError = "Invalid or incomplete Modbus hex payload";
    return false;
  }
  responseLen = hexLength / 2;
  if (responseLen > 256 || (responseLen != expectedBytes && responseLen != 5)) {
    lastError = "Unexpected Modbus payload length: " + String(responseLen);
    return false;
  }
  for (size_t i = 0; i < responseLen; ++i) {
    char byteText[3] = {hexReply[i * 2], hexReply[i * 2 + 1], 0};
    char* end = nullptr;
    const long value = strtol(byteText, &end, 16);
    if (!end || *end != '\0') {
      lastError = "Non-hex character in Modbus payload";
      return false;
    }
    response[i] = (uint8_t)value;
  }
  return true;
}

bool BleWibleTransport::readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters) {
  if (!connected) {
    lastError = "Not connected";
    return false;
  }
  
  if (count == 0 || !outBuffer) {
    lastError = "Invalid register read buffer/count";
    return false;
  }
  if (count > maxRegisters || count > 125) {
    lastError = "Count exceeds max registers for this transport";
    return false;
  }
  
  // Build Modbus RTU request (FC 0x03)
  uint8_t request[8];
  request[0] = 0x01; // Slave ID
  request[1] = 0x03; // Function code
  request[2] = (startAddr >> 8) & 0xFF;
  request[3] = startAddr & 0xFF;
  request[4] = (count >> 8) & 0xFF;
  request[5] = count & 0xFF;
  
  uint16_t crc = calculateCRC16(request, 6);
  request[6] = crc & 0xFF;
  request[7] = (crc >> 8) & 0xFF;
  
  uint8_t response[256];
  size_t responseLen = 0;
  
  if (!sendModbusFrame(request, 8, response, responseLen)) {
    return false;
  }
  
  // Parse response
  if (responseLen < 5) {
    lastError = "Response too short";
    return false;
  }
  
  if (response[0] != 0x01) {
    lastError = "Wrong slave ID in response";
    return false;
  }
  
  if (response[1] & 0x80) {
    if (responseLen != 5 || response[1] != 0x83) {
      lastError = "Malformed Modbus exception response";
      return false;
    }
    const uint16_t recv = (uint16_t)response[3] | ((uint16_t)response[4] << 8);
    if (calculateCRC16(response, 3) != recv) {
      lastError = "BLE exception CRC mismatch";
      return false;
    }
    lastError = "Modbus exception: " + String(response[2]);
    return false;
  }
  
  if (response[1] != 0x03) {
    lastError = "Wrong function code in response";
    return false;
  }
  
  uint8_t byteCount = response[2];
  if (responseLen != (size_t)(3 + byteCount + 2)) {
    lastError = "BLE Modbus response length mismatch";
    return false;
  }
  const uint16_t recv = (uint16_t)response[responseLen - 2] | ((uint16_t)response[responseLen - 1] << 8);
  if (calculateCRC16(response, responseLen - 2) != recv) {
    lastError = "BLE Modbus response CRC mismatch";
    return false;
  }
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

bool BleWibleTransport::writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) {
  if (readOnly) {
    lastError = "WRITE BLOCKED (read_only)";
    Serial.println("BleWibleTransport: WRITE BLOCKED (read_only)");
    return false;
  }
  
  if (!connected) {
    lastError = "Not connected";
    return false;
  }
  
  if (count == 0 || !values) {
    lastError = "Invalid register write buffer/count";
    return false;
  }
  if (count > 16) { // Conservative limit for BLE
    lastError = "Too many registers to write at once";
    return false;
  }
  
  // Build Modbus RTU request (FC 0x10)
  uint8_t request[256];
  request[0] = 0x01; // Slave ID
  request[1] = 0x10; // Function code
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
  
  if (!sendModbusFrame(request, requestLen, response, responseLen)) {
    return false;
  }
  
  // Parse write response
  if (responseLen != 8) {
    lastError = "Write response length mismatch";
    return false;
  }
  const uint16_t recv = (uint16_t)response[responseLen - 2] | ((uint16_t)response[responseLen - 1] << 8);
  if (calculateCRC16(response, responseLen - 2) != recv) {
    lastError = "BLE write response CRC mismatch";
    return false;
  }
  
  if (response[0] != 0x01 || response[1] != 0x10) {
    lastError = "Invalid write response";
    return false;
  }
  
  // Verify written registers match
  uint16_t respAddr = (response[2] << 8) | response[3];
  uint16_t respCount = (response[4] << 8) | response[5];
  
  if (respAddr != startAddr || respCount != count) {
    lastError = "Write response address/count mismatch";
    return false;
  }
  
  return true;
}

void BleWibleTransport::disconnect() {
  if (activeInstance == this) activeInstance = nullptr;
  if (client && client->isConnected()) {
    if (!keepConnected) {
      client->disconnect();
      Serial.println("BLE: Disconnected");
    } else {
      Serial.println("BLE: Keeping connection alive");
    }
  }
  
  if (client) {
    NimBLEDevice::deleteClient(client);
    client = nullptr;
  }
  
  writeChar = nullptr;
  notifyChar = nullptr;
  connected = false;
  portENTER_CRITICAL(&responseMux);
  responseComplete = true;
  portEXIT_CRITICAL(&responseMux);
  if (responseSemaphore) xSemaphoreGive(responseSemaphore);
}

uint16_t BleWibleTransport::calculateCRC16(const uint8_t* data, size_t len) {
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