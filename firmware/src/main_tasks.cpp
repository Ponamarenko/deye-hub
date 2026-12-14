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

extern GyverHub hub;
extern SettingsV2 settings;
extern TransportManager transport;
extern DeyeProtocol* deyeProtocol;
extern RegisterScanner registerScanner;
extern SemaphoreHandle_t transportMutex;
extern uint32_t lastSuccessfulPollMs;
extern uint8_t supervisorEscalation;
extern uint32_t rebootCount30min;

static uint32_t lastReconnectMs = 0;

void pollerTask(void*) {
  Serial.println("Poller started");
  while (true) {
    esp_task_wdt_reset();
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
