#pragma once

#include <Arduino.h>
#include "../protocol/RegisterMap.h"
#include "../transport/IModbusTransport.h"

// Forward declarations
class DeyeProtocol;
extern SemaphoreHandle_t transportMutex;

struct RegScanResult {
  uint16_t addr;
  const char* name;
  bool success;
  uint16_t rawValue[8];  // Up to 8 registers (for U64)
  uint8_t count;
  float scaledValue;      // Simple scale multiplication
  float calculatedValue;  // Proper formula (e.g., temp: (raw-1000)*0.1)
  const char* unit;
  const char* formula;    // Formula string for display
  const char* category;   // Category (PV, Battery, Grid, etc.)
  String error;
  uint32_t timestamp;
  bool unstable = false;
  bool suspect = false;
  bool skipped = false;
};

struct RegScanState {
  bool running = false;
  bool stopRequested = false;
  size_t currentIndex = 0;
  size_t totalRegisters = 0;
  size_t successCount = 0;
  size_t failCount = 0;
  RegScanResult* results = nullptr;  // PSRAM buffer, allocated in start()
  bool linkUnhealthy = false;
  uint8_t consecutiveTimeouts = 0;
  bool verifyMode = false;
  bool verifyPass = false;
  size_t verifyIndex = 0;
  size_t stableCount = 0;
  size_t unstableCount = 0;
  uint32_t lastFinishedMs = 0;  // millis() when last scan finished (0 = never)
  uint32_t pauseUntilMs = 0;    // millis() until which the scanner yields to the poller
  size_t skippedCount = 0;
};

class RegisterScanner {
public:
  RegisterScanner() = default;
  
  void begin(IModbusTransport* transport);
  bool start();  // false = no memory for the PSRAM results buffer
  void startVerify();
  void stop();
  void setScanModel(const String& model);
  void loop();
  
  const RegScanState& getState() const { return state; }
  bool isRunning() const { return state.running; }
  
private:
  RegScanState state;
  
  // Extended register list from modbus-registers JSON
  struct ExtReg {
    uint16_t addr;
    const char* name;
    const char* type;
    float scale;
    const char* unit;
    uint8_t count;  // Number of registers
    const char* formula;   // Formula string for display
    const char* category;  // Category (PV, Battery, Grid, etc.)
  };
  
  static const ExtReg EXTENDED_REGISTERS[];
  static const size_t EXTENDED_COUNT;  // defined from sizeof(table) in .cpp
  
  uint8_t modelFilter = 1;  // 1 = LP1 (skip LP3), 2 = LP3, 3 = all
  bool includeRegister(const ExtReg& reg) const;
  static bool isSuspectRegister(const ExtReg& reg);
  // Reads one register. The caller must hold transportMutex.
  void scanRegister(const ExtReg& reg, RegScanResult& result);
  float decodeValue(const ExtReg& reg, const uint16_t* raw);
  float calculateProperValue(const ExtReg& reg, const uint16_t* raw);
};

extern RegisterScanner registerScanner;
