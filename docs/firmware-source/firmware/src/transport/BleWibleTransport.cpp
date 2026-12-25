#include "BleWibleTransport.h"

BleWibleTransport* BleWibleTransport::s_instance = nullptr;
bool BleWibleTransport::s_enabled = false;
void BleWibleTransport::setEnabled(bool enabled) {
  s_enabled = enabled;
  if (!enabled && NimBLEDevice::getInitialized()) NimBLEDevice::deinit();
}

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
  if (!s_enabled) { lastError = "BLE disabled in settings (ble_enabled=false)"; return false; }
  if (connected && client && client->isConnected()) {
    return true;
  }

  s_instance = this;
  
  lastError = "";
  responseBuffer = "";
  expectedResponseLen = 0;
  responseComplete = false;
  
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
  
  // Subscribe to notifications
  if (notifyChar) {
    notifyChar->subscribe(true, notifyCallback);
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
  if (!s_instance || !data || len == 0) return;
  BleWibleTransport* self = s_instance;
  for (size_t i = 0; i < len; i++) {
    self->responseBuffer += (char)data[i];
  }
  // Mark complete when the logger terminates a line or reports a result.
  if (self->responseBuffer.indexOf('\n') >= 0 ||
      self->responseBuffer.indexOf("+ok=") >= 0 ||
      self->responseBuffer.indexOf("+err") >= 0) {
    self->responseComplete = true;
  }
}

bool BleWibleTransport::sendATCommand(const String& cmd, String& response, uint32_t timeoutMs) {
  if (!writeChar) {
    lastError = "Write characteristic not available";
    return false;
  }
  
  String fullCmd = cmd + "\n";
  responseBuffer = "";
  expectedResponseLen = 0;
  responseComplete = false;
  
  // Send command
  if (!writeChar->writeValue((uint8_t*)fullCmd.c_str(), fullCmd.length(), false)) {
    lastError = "Failed to write AT command";
    return false;
  }
  
  // Wait for response
  if (!waitForResponse(timeoutMs)) {
    lastError = "Timeout waiting for AT response";
    return false;
  }
  
  response = responseBuffer;
  return true;
}

bool BleWibleTransport::waitForResponse(uint32_t timeoutMs) {
  // In a real implementation, this would use the semaphore
  // For now, simple polling
  uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    if (responseComplete) {
      return true;
    }
    delay(10);
  }
  return false;
}

bool BleWibleTransport::sendModbusFrame(const uint8_t* frame, size_t frameLen, uint8_t* response, size_t& responseLen) {
  // Convert frame to hex string
  String hexFrame = "";
  hexFrame.reserve(frameLen * 2);
  for (size_t i = 0; i < frameLen; i++) {
    char buf[3];
    sprintf(buf, "%02X", frame[i]);
    hexFrame += buf;
  }
  
  String cmd = "AT+INVDATA=" + String(frameLen) + "," + hexFrame;
  String respStr;
  
  if (!sendATCommand(cmd, respStr, timeoutMs)) {
    return false;
  }
  
  // Parse response: +ok=<HEX_REPLY>
  if (!respStr.startsWith("+ok=")) {
    lastError = "Invalid response format: " + respStr;
    return false;
  }
  
  String hexResp = respStr.substring(4); // Skip "+ok="
  hexResp.trim();
  
  // Convert hex to bytes
  responseLen = hexResp.length() / 2;
  if (responseLen > 256) responseLen = 256;
  
  for (size_t i = 0; i < responseLen; i++) {
    String byteStr = hexResp.substring(i * 2, i * 2 + 2);
    response[i] = (uint8_t)strtol(byteStr.c_str(), nullptr, 16);
  }
  
  return true;
}

bool BleWibleTransport::readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* outBuffer, uint16_t maxRegisters) {
  if (!connected) {
    lastError = "Not connected";
    return false;
  }
  
  if (count > maxRegisters) {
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
    // Exception response
    lastError = "Modbus exception: " + String(response[2]);
    return false;
  }
  
  if (response[1] != 0x03) {
    lastError = "Wrong function code in response";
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
  
  lastError = "";                                // a good read clears the text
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
  if (responseLen < 6) {
    lastError = "Write response too short";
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
  if (s_instance == this) s_instance = nullptr;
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
int BleWibleTransport::scanDevices(std::vector<BleDevice>& out, uint32_t timeoutMs) {
  if (!s_enabled) return 0;
  out.clear();
  if (!NimBLEDevice::getInitialized()) {
    NimBLEDevice::init("DeyeHub");
  }
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!scan) return 0;
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
  NimBLEScanResults results = scan->start(timeoutMs / 1000, false);
  for (int i = 0; i < (int)results.getCount(); i++) {
    NimBLEAdvertisedDevice dev = results.getDevice(i);
    BleDevice d;
    d.mac = dev.getAddress().toString().c_str();
    d.name = dev.getName().c_str();
    d.rssi = dev.getRSSI();
    out.push_back(d);
  }
  scan->clearResults();
  return (int)out.size();
}

bool BleWibleTransport::discover(String& outMac, String& outName, uint32_t timeoutMs) {
  if (!s_enabled) return false;
  if (!NimBLEDevice::getInitialized()) {
    NimBLEDevice::init("DeyeHub");
  }
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!scan) return false;
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
  NimBLEScanResults results = scan->start(timeoutMs / 1000, false);
  bool found = false;
  for (int i = 0; i < (int)results.getCount(); i++) {
    NimBLEAdvertisedDevice dev = results.getDevice(i);
    String name = dev.getName().c_str();
    if (name.startsWith("AP_") || name.indexOf("Deye") >= 0 || name.indexOf("WiBLE") >= 0) {
      outMac = dev.getAddress().toString().c_str();
      outName = name;
      found = true;
      break;
    }
  }
  scan->clearResults();
  return found;
}
