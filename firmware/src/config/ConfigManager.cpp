#include "ConfigManager.h"

ConfigManager::ConfigManager() : provisioningMode(false) {}

bool ConfigManager::load() {
  File file = LittleFS.open("/config.json", "r");
  if (!file) {
    Serial.println("No config file found");
    return false;
  }
  
  size_t size = file.size();
  std::unique_ptr<char[]> buf(new char[size]);
  file.readBytes(buf.get(), size);
  file.close();
  
  DeserializationError error = deserializeJson(config, buf.get());
  if (error) {
    Serial.print("Failed to parse config: ");
    Serial.println(error.c_str());
    return false;
  }
  
  Serial.println("Config loaded successfully");
  return true;
}

bool ConfigManager::save() {
  File file = LittleFS.open("/config.json", "w");
  if (!file) {
    Serial.println("Failed to open config file for writing");
    return false;
  }
  
  serializeJson(config, file);
  file.close();
  
  Serial.println("Config saved successfully");
  return true;
}

void ConfigManager::startProvisioning() {
  provisioningMode = true;
  Serial.println("Starting provisioning mode...");
  // Здесь будет запуск веб-сервера с Captive Portal
}