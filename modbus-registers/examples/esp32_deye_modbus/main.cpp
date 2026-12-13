// ============================================================================
// ESP32 Deye Inverter Modbus Client
// Supports: LP1 (Single Phase) & LP3 (Three Phase)
// Transport: RS485 (Modbus RTU) OR SolarMan V5 (WiFi TCP 8899)
// MQTT: EMQX Cloud TLS 8883
// ============================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <ModbusMaster.h>

// ============================================================================
// USER CONFIGURATION - MODIFY THESE VALUES
// ============================================================================

// WiFi Credentials
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// MQTT Broker (EMQX Cloud Serverless)
const char* MQTT_HOST     = "your-instance.emqxsl.com";
const uint16_t MQTT_PORT  = 8883;
const char* MQTT_USER     = "YOUR_MQTT_USER";
const char* MQTT_PASS     = "YOUR_MQTT_PASSWORD";
const char* TOPIC_PUB     = "deye/telemetry";
const char* TOPIC_SUB     = "deye/command";
const char* TOPIC_ACK     = "deye/ack";

// Inverter Model Selection
// false = LP1 (Single Phase: SG01LP1/SG03LP1/SG05LP1)
// true  = LP3 (Three Phase: SG04LP3/SG05LP3/HP3 8K-12K)
const bool IS_THREE_PHASE_LP3 = false;

// Transport Selection
// false = RS485 cable (Modbus RTU 9600 8N1)
// true  = SolarMan V5 WiFi (TCP 8899)
const bool USE_SOLARMAN_WIFI = false;

// RS485 Configuration (if USE_SOLARMAN_WIFI == false)
#define RX_PIN 16
#define TX_PIN 17
// #define MAX485_DE_RE_PIN 4  // Uncomment if using MAX485 with manual DE/RE

// SolarMan V5 Configuration (if USE_SOLARMAN_WIFI == true)
const char* LOGGER_IP       = "192.168.1.100";  // Deye WiFi dongle local IP
const uint16_t LOGGER_PORT  = 8899;
const uint32_t LOGGER_SN    = 2712345678UL;     // Logger serial from sticker

#define DEYE_SLAVE_ID 1
#define DEYE_BAUDRATE 9600

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================
WiFiClientSecure espSecureClient;
PubSubClient mqttClient(espSecureClient);

HardwareSerial rs485Serial(1);
ModbusMaster node;
WiFiClient solarmanTcpClient;
uint16_t solarmanSeq = 1;

struct DeyeTelemetry {
  // Common fields
  float batteryVoltage = 0.0f;
  uint16_t batterySoc = 0;
  float batteryCurrent = 0.0f;
  int16_t batteryPower = 0;
  int16_t gridPower = 0;
  int16_t loadPower = 0;
  uint16_t pv1Power = 0;
  uint16_t pv2Power = 0;
  float gridVoltage = 0.0f;
  uint16_t workMode = 0;
  
  // LP3 additional fields
  float gridL2Voltage = 0.0f;
  float gridL3Voltage = 0.0f;
  int16_t gridL2Power = 0;
  int16_t gridL3Power = 0;
  int16_t loadL2Power = 0;
  int16_t loadL3Power = 0;
  uint16_t pv3Power = 0;
  uint16_t pv4Power = 0;
  
  bool valid = false;
  uint32_t lastUpdate = 0;
};

DeyeTelemetry deyeData;

// ============================================================================
// CRC16 MODBUS
// ============================================================================
uint16_t calcModbusCRC16(const uint8_t* buf, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t pos = 0; pos < len; pos++) {
    crc ^= (uint16_t)buf[pos];
    for (int i = 8; i != 0; i--) {
      if ((crc & 0x0001) != 0) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

// ============================================================================
// SOLARMAN V5 PROTOCOL (TCP 8899)
// ============================================================================
bool solarmanSendModbus(const uint8_t* modbusPdu, size_t pduLen, uint8_t* modbusRespOut, size_t* respLenOut) {
  if (!solarmanTcpClient.connected()) {
    if (!solarmanTcpClient.connect(LOGGER_IP, LOGGER_PORT, 2000)) {
      Serial.println("[SOLARMAN] Connection failed to TCP 8899");
      return false;
    }
    Serial.println("[SOLARMAN] Connected to logger");
  }

  // Build Modbus RTU frame (PDU + CRC16)
  uint8_t rtuFrame[64];
  if (pduLen + 2 > sizeof(rtuFrame)) return false;
  memcpy(rtuFrame, modbusPdu, pduLen);
  uint16_t crc = calcModbusCRC16(modbusPdu, pduLen);
  rtuFrame[pduLen]     = crc & 0xFF;
  rtuFrame[pduLen + 1] = (crc >> 8) & 0xFF;
  size_t rtuLen = pduLen + 2;

  // Build SolarMan V5 frame
  uint8_t v5Frame[128];
  uint16_t payloadLen = 15 + rtuLen;

  v5Frame[0] = 0xA5;                          // Start byte
  v5Frame[1] = payloadLen & 0xFF;             // Length Low
  v5Frame[2] = (payloadLen >> 8) & 0xFF;      // Length High
  v5Frame[3] = 0x10;                          // Control Code Low (0x4510)
  v5Frame[4] = 0x45;                          // Control Code High
  v5Frame[5] = solarmanSeq & 0xFF;            // Sequence Low
  v5Frame[6] = (solarmanSeq >> 8) & 0xFF;     // Sequence High
  solarmanSeq++;

  // Logger Serial Number (Little Endian)
  v5Frame[7]  = (LOGGER_SN >> 0) & 0xFF;
  v5Frame[8]  = (LOGGER_SN >> 8) & 0xFF;
  v5Frame[9]  = (LOGGER_SN >> 16) & 0xFF;
  v5Frame[10] = (LOGGER_SN >> 24) & 0xFF;

  v5Frame[11] = 0x02;                         // Frame Type: Solar Inverter
  memset(&v5Frame[12], 0x00, 14);             // SensorType(2) + Timers(12)

  memcpy(&v5Frame[26], rtuFrame, rtuLen);     // Embed Modbus RTU

  // V5 Checksum (sum of bytes [1] to end of Modbus RTU)
  uint8_t v5Checksum = 0;
  for (size_t i = 1; i < 26 + rtuLen; i++) {
    v5Checksum += v5Frame[i];
  }
  v5Frame[26 + rtuLen] = v5Checksum;
  v5Frame[27 + rtuLen] = 0x15;                // End byte

  size_t totalFrameLen = 28 + rtuLen;

  // Clear buffer and send
  while (solarmanTcpClient.available()) solarmanTcpClient.read();
  solarmanTcpClient.write(v5Frame, totalFrameLen);

  // Wait for response
  unsigned long startWait = millis();
  while (solarmanTcpClient.available() < 29 && millis() - startWait < 1500) {
    delay(10);
  }

  size_t avail = solarmanTcpClient.available();
  if (avail < 29 || avail > 200) {
    Serial.printf("[SOLARMAN] Invalid response length: %u\n", (unsigned)avail);
    solarmanTcpClient.stop();
    return false;
  }

  uint8_t rxBuf[200];
  size_t rxLen = solarmanTcpClient.readBytes(rxBuf, avail);

  // Validate V5 frame
  if (rxBuf[0] != 0xA5 || rxBuf[rxLen - 1] != 0x15) {
    Serial.println("[SOLARMAN] Invalid V5 frame format");
    return false;
  }

  // Extract Modbus RTU response (starts at offset 25)
  if (rxLen <= 27) return false;
  size_t modbusReplyLen = rxLen - 25 - 2;  // Exclude V5 header + checksum + 0x15
  memcpy(modbusRespOut, &rxBuf[25], modbusReplyLen);
  *respLenOut = modbusReplyLen;
  return true;
}

// ============================================================================
// RS485 CALLBACKS (for MAX485 with manual DE/RE)
// ============================================================================
void preTransmission() {
#ifdef MAX485_DE_RE_PIN
  digitalWrite(MAX485_DE_RE_PIN, HIGH);
#endif
}

void postTransmission() {
#ifdef MAX485_DE_RE_PIN
  digitalWrite(MAX485_DE_RE_PIN, LOW);
#endif
}

// ============================================================================
// MODBUS ABSTRACTION (RS485 or SolarMan V5)
// ============================================================================
bool readDeyeRegisters(uint16_t startReg, uint16_t count, uint16_t* outRegs) {
  if (!USE_SOLARMAN_WIFI) {
    // RS485 path
    uint8_t res = node.readHoldingRegisters(startReg, count);
    if (res != node.ku8MBSuccess) {
      Serial.printf("[RS485 ERR] Reg 0x%04X (%u regs), Code: 0x%02X\n", startReg, count, res);
      return false;
    }
    for (uint16_t i = 0; i < count; i++) {
      outRegs[i] = node.getResponseBuffer(i);
    }
    return true;
  } else {
    // SolarMan V5 path
    uint8_t pdu[6] = {
      DEYE_SLAVE_ID,
      0x03,
      (uint8_t)(startReg >> 8),
      (uint8_t)(startReg & 0xFF),
      (uint8_t)(count >> 8),
      (uint8_t)(count & 0xFF)
    };
    uint8_t reply[128];
    size_t replyLen = 0;
    if (!solarmanSendModbus(pdu, 6, reply, &replyLen)) return false;

    // Validate Modbus response
    if (replyLen < (size_t)(5 + count * 2) || reply[1] != 0x03) {
      Serial.printf("[SOLARMAN MODBUS ERR] Reg 0x%04X, Func: 0x%02X, Len: %u\n", startReg, reply[1], (unsigned)replyLen);
      return false;
    }
    for (uint16_t i = 0; i < count; i++) {
      outRegs[i] = ((uint16_t)reply[3 + i * 2] << 8) | reply[4 + i * 2];
    }
    return true;
  }
}

bool writeDeyeRegister(uint16_t regAddress, uint16_t value) {
  // Safety check: prevent writing to dangerous registers
  if (!IS_THREE_PHASE_LP3 && regAddress == 80) {
    Serial.println("[SAFETY] Blocked write to register 80 (Deep Sleep) on LP1!");
    return false;
  }
  if (IS_THREE_PHASE_LP3 && regAddress <= 50) {
    Serial.println("[SAFETY] Blocked write to system register 0-50 on LP3!");
    return false;
  }

  bool writeOk = false;
  if (!USE_SOLARMAN_WIFI) {
    uint8_t res = node.writeSingleRegister(regAddress, value);
    writeOk = (res == node.ku8MBSuccess);
  } else {
    uint8_t pdu[6] = {
      DEYE_SLAVE_ID,
      0x06,
      (uint8_t)(regAddress >> 8),
      (uint8_t)(regAddress & 0xFF),
      (uint8_t)(value >> 8),
      (uint8_t)(value & 0xFF)
    };
    uint8_t reply[64];
    size_t replyLen = 0;
    if (solarmanSendModbus(pdu, 6, reply, &replyLen) && replyLen >= 8 && reply[1] == 0x06) {
      writeOk = true;
    }
  }

  if (!writeOk) {
    Serial.printf("[WRITE ERR] Failed to write Reg 0x%04X = %u\n", regAddress, value);
    return false;
  }

  delay(80);  // Wait for inverter to process

  // Verify by reading back
  uint16_t checkVal = 0;
  if (readDeyeRegisters(regAddress, 1, &checkVal) && checkVal == value) {
    Serial.printf("[WRITE OK] Reg 0x%04X = %u verified\n", regAddress, value);
    return true;
  }

  Serial.printf("[VERIFY WARN] Reg 0x%04X read back %u instead of %u\n", regAddress, checkVal, value);
  return false;
}

// ============================================================================
// LP1 TELEMETRY POLLING
// ============================================================================
bool pollDeyeLP1() {
  uint16_t buf[16];

  // Batch 1: Registers 169-184 (16 regs) - Grid, CT, Load, Battery V/SOC
  if (!readDeyeRegisters(169, 16, buf)) return false;
  deyeData.gridPower      = (int16_t)buf[0];         // 169: Grid Power (W)
  deyeData.loadPower      = (int16_t)buf[9];         // 178: Load Power (W)
  deyeData.batteryVoltage = buf[14] * 0.01f;         // 183: Battery V
  deyeData.batterySoc     = buf[15];                 // 184: Battery SOC (%)
  delay(80);

  // Batch 2: Registers 186-191 (6 regs) - PV Power, Battery Power/Current
  if (!readDeyeRegisters(186, 6, buf)) return false;
  deyeData.pv1Power       = buf[0];                  // 186: PV1 (W)
  deyeData.pv2Power       = buf[1];                  // 187: PV2 (W)
  deyeData.batteryPower   = (int16_t)buf[4];         // 190: Battery Power (W)
  deyeData.batteryCurrent = (int16_t)buf[5] * 0.01f; // 191: Battery Current (A)
  delay(80);

  // Batch 3: Grid Voltage (150) and Work Mode (244)
  if (readDeyeRegisters(150, 1, buf)) deyeData.gridVoltage = buf[0] * 0.1f;
  delay(60);
  if (readDeyeRegisters(244, 1, buf)) deyeData.workMode = buf[0];

  // Fix battery current sign based on battery status
  // Note: Would need to read register 189 for this, skipping for simplicity
  
  deyeData.valid = true;
  deyeData.lastUpdate = millis();
  return true;
}

// ============================================================================
// LP3 TELEMETRY POLLING
// ============================================================================
bool pollDeyeLP3() {
  uint16_t buf[16];

  // Batch 1: Battery (587-591, 5 regs)
  if (!readDeyeRegisters(587, 5, buf)) return false;
  deyeData.batteryVoltage = buf[0] * 0.01f;          // 587: Battery V
  deyeData.batterySoc     = buf[1];                  // 588: Battery SOC (%)
  deyeData.batteryPower   = (int16_t)buf[3];         // 590: Battery Power (W)
  deyeData.batteryCurrent = (int16_t)buf[4] * 0.01f; // 591: Battery Current (A)
  delay(80);

  // Batch 2: Grid L1 Voltage (598) and CT Total Power (619)
  if (readDeyeRegisters(598, 1, buf)) deyeData.gridVoltage = buf[0] * 0.1f;  // L1
  delay(60);
  if (readDeyeRegisters(619, 1, buf)) deyeData.gridPower = (int16_t)buf[0];  // CT Total
  delay(60);

  // Batch 3: Load Total Power (653)
  if (readDeyeRegisters(653, 1, buf)) deyeData.loadPower = (int16_t)buf[0];
  delay(60);

  // Batch 4: PV Power (672-673)
  if (readDeyeRegisters(672, 2, buf)) {
    deyeData.pv1Power = buf[0];
    deyeData.pv2Power = buf[1];
  }
  delay(60);

  // Batch 5: Work Mode (142)
  if (readDeyeRegisters(142, 1, buf)) deyeData.workMode = buf[0];

  deyeData.valid = true;
  deyeData.lastUpdate = millis();
  return true;
}

// ============================================================================
// MQTT HANDLING
// ============================================================================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload, length);
  if (err) {
    Serial.printf("[MQTT] JSON parse error: %s\n", err.c_str());
    return;
  }

  const char* cmd = doc["cmd"];
  if (!cmd) return;

  uint16_t val = doc["val"] | 0;
  bool ok = false;

  if (strcmp(cmd, "set_charge_current") == 0) {
    ok = writeDeyeRegister(IS_THREE_PHASE_LP3 ? 108 : 210, val);
  } else if (strcmp(cmd, "set_discharge_current") == 0) {
    ok = writeDeyeRegister(IS_THREE_PHASE_LP3 ? 109 : 211, val);
  } else if (strcmp(cmd, "set_grid_charge") == 0) {
    ok = writeDeyeRegister(IS_THREE_PHASE_LP3 ? 130 : 232, val ? 1 : 0);
  } else if (strcmp(cmd, "set_gen_charge") == 0) {
    ok = writeDeyeRegister(IS_THREE_PHASE_LP3 ? 127 : 231, val ? 1 : 0);
  } else if (strcmp(cmd, "set_work_mode") == 0 && val <= 2) {
    ok = writeDeyeRegister(IS_THREE_PHASE_LP3 ? 142 : 244, val);
  } else if (strcmp(cmd, "set_solar_sell") == 0) {
    ok = writeDeyeRegister(IS_THREE_PHASE_LP3 ? 145 : 247, val ? 1 : 0);
  } else if (strcmp(cmd, "set_gen_charge_current") == 0) {
    if (IS_THREE_PHASE_LP3) ok = writeDeyeRegister(126, val);
  } else if (strcmp(cmd, "write_reg") == 0 && doc["reg"].is<uint16_t>()) {
    uint16_t reg = doc["reg"];
    ok = writeDeyeRegister(reg, val);
  }

  // Publish acknowledgment
  JsonDocument ack;
  ack["cmd"] = cmd;
  ack["val"] = val;
  ack["ok"]  = ok;
  char ackBuf[128];
  serializeJson(ack, ackBuf);
  mqttClient.publish(TOPIC_ACK, ackBuf);
  Serial.printf("[MQTT ACK] %s\n", ackBuf);
}

void ensureConnections() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("[WiFi] Connecting...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.printf("\n[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
  }

  if (!mqttClient.connected()) {
    Serial.print("[MQTT] Connecting to EMQX TLS 8883...");
    String clientId = "ESP32-Deye-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println(" OK!");
      mqttClient.subscribe(TOPIC_SUB);
      Serial.printf("[MQTT] Subscribed to %s\n", TOPIC_SUB);
    } else {
      Serial.printf(" Failed rc=%d\n", mqttClient.state());
    }
  }
}

void publishTelemetry() {
  if (!deyeData.valid || !mqttClient.connected()) return;

  JsonDocument doc;
  doc["bat_v"]    = deyeData.batteryVoltage;
  doc["bat_soc"]  = deyeData.batterySoc;
  doc["bat_a"]    = deyeData.batteryCurrent;
  doc["bat_w"]    = deyeData.batteryPower;
  doc["grid_w"]   = deyeData.gridPower;
  doc["grid_v"]   = deyeData.gridVoltage;
  doc["load_w"]   = deyeData.loadPower;
  doc["pv1_w"]    = deyeData.pv1Power;
  doc["pv2_w"]    = deyeData.pv2Power;
  doc["mode"]     = deyeData.workMode;
  doc["ts"]       = deyeData.lastUpdate / 1000;

  // LP3 additional fields
  if (IS_THREE_PHASE_LP3) {
    doc["grid_l2_v"] = deyeData.gridL2Voltage;
    doc["grid_l3_v"] = deyeData.gridL3Voltage;
    doc["pv3_w"] = deyeData.pv3Power;
    doc["pv4_w"] = deyeData.pv4Power;
  }

  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer);
  mqttClient.publish(TOPIC_PUB, jsonBuffer);
  Serial.printf("[PUB] %s\n", jsonBuffer);
}

// ============================================================================
// SETUP & LOOP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== ESP32 Deye Modbus Client ===");
  Serial.printf("Model: %s\n", IS_THREE_PHASE_LP3 ? "LP3 (Three Phase)" : "LP1 (Single Phase)");
  Serial.printf("Transport: %s\n", USE_SOLARMAN_WIFI ? "SolarMan V5 WiFi" : "RS485 Cable");

  if (!USE_SOLARMAN_WIFI) {
#ifdef MAX485_DE_RE_PIN
    pinMode(MAX485_DE_RE_PIN, OUTPUT);
    digitalWrite(MAX485_DE_RE_PIN, LOW);
#endif
    rs485Serial.begin(DEYE_BAUDRATE, SERIAL_8N1, RX_PIN, TX_PIN);
    node.begin(DEYE_SLAVE_ID, rs485Serial);
    node.preTransmission(preTransmission);
    node.postTransmission(postTransmission);
    Serial.println("[RS485] Initialized");
  } else {
    Serial.printf("[SOLARMAN] Logger IP: %s:%u, SN: %u\n", LOGGER_IP, LOGGER_PORT, LOGGER_SN);
  }

  // MQTT TLS setup
  espSecureClient.setInsecure();  // For testing; use proper CA in production
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setBufferSize(512);

  ensureConnections();
}

unsigned long lastPollMs = 0;
const unsigned long POLL_INTERVAL_MS = 5000;

void loop() {
  ensureConnections();
  mqttClient.loop();

  if (millis() - lastPollMs >= POLL_INTERVAL_MS) {
    lastPollMs = millis();
    bool ok = IS_THREE_PHASE_LP3 ? pollDeyeLP3() : pollDeyeLP1();
    if (ok) {
      publishTelemetry();
    } else {
      Serial.println("[POLL] Failed to read telemetry");
    }
  }
}