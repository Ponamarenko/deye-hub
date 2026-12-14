/*
 * Deye Hub v2 — FreeRTOS tasks: poller, scanner, watchdog/supervisor.
 * Split from main.cpp to keep the entry point small.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <ArduinoJson.h>
#include <GyverHub.h>

#include "v2/settings_v2.h"
#include "transport/TransportManager.h"
#include "transport/IModbusTransport.h"
#include "protocol/DeyeProtocol.h"
#include "protocol/TelemetryCache.h"
#include "protocol/HistoryBuffer.h"
#include "diag/RegisterScanner.h"
#include "diag/RuntimeStats.h"
#include "network/LoggerDiscovery.h"
#include "network/DiscoveryGate.h"
#include "transport/SolarmanV5Transport.h"
#include "../include/LoggerIdentity.h"
#include <PairsFile.h>
#include <LittleFS.h>

extern GyverHub hub;
extern SettingsV2 settings;
extern TransportManager transport;
extern DeyeProtocol* deyeProtocol;
extern RegisterScanner registerScanner;
extern SemaphoreHandle_t transportMutex;
extern uint32_t lastSuccessfulPollMs;
extern uint8_t supervisorEscalation;
extern uint32_t rebootCount30min;
extern PairsFile cfg;
extern gh::Log sysLog;
extern volatile bool telemetryDirty;

String discStatus = "Не запускался";
static volatile bool discCancel = false;
static volatile bool discRunning = false;
static uint32_t discRequestedSn = 0;

static uint32_t lastReconnectMs = 0;
static uint32_t lastSettingsMs = 0;

void pollerTask(void*) {
  Serial.println("Poller started");
  while (true) {
    esp_task_wdt_reset();
    if (DiscoveryGate::active()) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
    if (WiFi.status() == WL_CONNECTED) {
      if (!transport.isConnected()) {
        if (millis() - lastReconnectMs > 5000) {
          lastReconnectMs = millis();
          transport.reconnect();
        }
      } else if (deyeProtocol) {
        StaticJsonDocument<4096> telemetry;
        telemetry.clear();
        bool ok = false;
        if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
          deyeProtocol->setTransport(transport.getTransport());
          ok = deyeProtocol->readTelemetry(telemetry, true);
          xSemaphoreGive(transportMutex);
        }
        if (ok) {
          // Adapter: telemetry JSON -> SettingsV2 cache for build()/sendUpdate()
          {
            auto gf = [](JsonVariantConst o, const char* k, float def) -> float {
              if (o.isNull()) return def;
              JsonVariantConst v = o[k];
              if (v.isNull()) return def;
              if (v.is<float>()) return v.as<float>();
              if (v.is<int>()) return (float)v.as<int>();
              return def;
            };
            JsonObjectConst pvO = telemetry["pv"].as<JsonObjectConst>();
            JsonObjectConst batO = telemetry["battery"].as<JsonObjectConst>();
            JsonObjectConst gridO = telemetry["grid"].as<JsonObjectConst>();
            JsonObjectConst loadO = telemetry["load"].as<JsonObjectConst>();
            settings.pvW = gf(pvO, "power_w", gf(pvO, "pv1_w", 0) + gf(pvO, "pv2_w", 0));
            settings.battW = gf(batO, "power_w", 0);
            settings.battV = gf(batO, "voltage_v", 0);
            settings.soc = (int)gf(batO, "soc", 0);
            settings.gridW = gf(gridO, "power_w", 0);
            settings.gridL1V = gf(gridO, "voltage_l1_v", gf(gridO, "voltage_v", 0));
            settings.gridL2V = gf(gridO, "voltage_l2_v", 0);
            settings.gridL3V = gf(gridO, "voltage_l3_v", 0);
            settings.loadW = gf(loadO, "power_w", 0);
            const char* ser = telemetry["serial"] | "";
            if (ser && ser[0]) settings.inverterSerial = ser;
            settings.transportConnected = true;
            telemetryDirty = true;
          }
          lastSuccessfulPollMs = millis();
          supervisorEscalation = 0;
          String s; serializeJson(telemetry, s);
          TelemetryCache::set(s);
          HistoryBuffer::noteTelemetry(telemetry.as<JsonVariantConst>());
          RuntimeStats::noteCycle(0, true, 0, 0, false, "");
        } else {
          String msg = "Poller fail: " + String(deyeProtocol->getLastError());
          RuntimeStats::noteLog(msg.c_str());
        }
      }
    }
    if (transport.isConnected() && deyeProtocol && millis() - lastSettingsMs > 60000UL) {
      lastSettingsMs = millis();
      StaticJsonDocument<2048> sdoc;
      bool sok = false;
      if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
        sok = deyeProtocol->readSettings(sdoc);
        xSemaphoreGive(transportMutex);
      }
      if (sok) {
        JsonObjectConst s = sdoc["settings"].as<JsonObjectConst>();
        if (!s.isNull()) {
          settings.invMaxChargeA = s["max_charge_a"] | 0;
          settings.invMaxDischargeA = s["max_discharge_a"] | 0;
          settings.invGridChargeA = s["grid_charge_a"] | 0;
          settings.invGridCharge = (bool)(s["grid_charge"] | false);
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(settings.pollIntervalSec * 1000));
  }
}

void scannerTask(void*) {
  while (true) {
    esp_task_wdt_reset();
    if (registerScanner.isRunning()) registerScanner.loop();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void watchdogTask(void*) {
  while (true) {
    esp_task_wdt_reset();
    if (lastSuccessfulPollMs && millis() - lastSuccessfulPollMs > 600000UL && supervisorEscalation < 4) {
      supervisorEscalation++;
      switch (supervisorEscalation) {
        case 1: RuntimeStats::noteLog("Supervisor: transport reconnect"); transport.reconnect(); break;
        case 2: RuntimeStats::noteLog("Supervisor: wifi reconnect"); WiFi.reconnect(); break;
        case 3: RuntimeStats::noteLog("Supervisor: network tick"); hub.tick(); break;
        case 4:
          if (rebootCount30min < 3) { rebootCount30min++; ESP.restart(); }
          else RuntimeStats::noteLog("Supervisor: degraded, no reboot loop");
          break;
      }
    }
    for (int i = 0; i < 30; i++) { vTaskDelay(pdMS_TO_TICKS(1000)); esp_task_wdt_reset(); }
  }
}

// ---- Logger discovery (manual, from Inverter tab) -------------------------
static void discoveryTask(void*) {
  DiscoveryGate::begin(120000);
  discStatus = "Сканирование сети…";
  bool locked = transportMutex && xSemaphoreTake(transportMutex, pdMS_TO_TICKS(20000)) == pdTRUE;
  if (!locked) {
    discStatus = "Транспорт занят, поиск отменён";
    DiscoveryGate::end();
    discRunning = false;
    vTaskDelete(nullptr);
    return;
  }
  auto cands = LoggerDiscovery::scanTcpCandidates(
      WiFi.localIP().toString(), WiFi.subnetMask().toString(), WiFi.gatewayIP().toString(),
      &discCancel, settings.inverterIp, nullptr);
  discStatus = "Кандидатов TCP/8899: " + String(cands.size());
  const uint32_t verifyStart = millis();
  bool found = false;
  for (const String& ip : cands) {
    if (discCancel || millis() - verifyStart > 90000UL) break;
    uint32_t probeSn = discRequestedSn ? discRequestedSn : settings.inverterSn;
    String httpInv;
    if (!probeSn) {
      LoggerDiscovery::Result hr;
      if (LoggerDiscovery::fetchHttpIdentity(ip, hr)) { probeSn = hr.sn; httpInv = hr.inverterSerial; }
    }
    SolarmanV5Transport cand(ip, probeSn, settings.modbusSlaveId);
    cand.setTimeout(5000);
    cand.setReadOnly(true);
    uint16_t sregs[5] = {0};
    bool ok = false;
    for (int round = 0; round < 3 && !ok; round++) ok = cand.readHoldingRegisters(0x0003, 5, sregs, 5);
    if (!ok) { discStatus = ip + " отклонён: " + String(cand.getLastError()); continue; }
    uint16_t regs[8] = {0};
    for (int i = 0; i < 5; i++) regs[3 + i] = sregs[i];
    String invSer = autoconfig::inverterSerialFromRegisters(regs).c_str();
    if (invSer.isEmpty()) invSer = httpInv;
    const uint32_t eff = cand.getSerial();
    if (!eff || (probeSn && eff != probeSn) || invSer.isEmpty()) {
      discStatus = ip + " отклонён (SN/серийник не подтверждены)";
      continue;
    }
    cfg.set("inverter_ip", ip);
    cfg.set("inverter_sn", String(eff));
    cfg.set("inverter_serial", invSer);
    settings.inverterIp = ip;
    settings.inverterSn = eff;
    settings.inverterSerial = invSer;
    transport.setInverterIP(ip);
    if (deyeProtocol) deyeProtocol->setTransport(transport.getTransport());
    RuntimeStats::noteDiscovery(true, ip, eff, "verified v2 discovery");
    discStatus = "Найден " + ip + " · SN логгера " + String(eff) + " · SN инвертора " + invSer;
    sysLog.println(discStatus);
    found = true;
    break;
  }
  if (!found && !discCancel) discStatus = "Подтверждённый логгер не найден";
  if (discCancel) discStatus = "Поиск отменён";
  xSemaphoreGive(transportMutex);
  DiscoveryGate::end();
  discRunning = false;
  vTaskDelete(nullptr);
}

bool startLoggerDiscovery(uint32_t requestSn) {
  if (discRunning) return false;
  discRequestedSn = requestSn;
  discCancel = false;
  discRunning = true;
  if (xTaskCreatePinnedToCore(discoveryTask, "LogDisc", 12288, nullptr, 2, nullptr, 1) != pdPASS) {
    discRunning = false;
    return false;
  }
  return true;
}

void cancelLoggerDiscovery() { discCancel = true; }
