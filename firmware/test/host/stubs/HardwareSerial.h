#pragma once
#include "Arduino.h"
#include <cstddef>
#include <cstdint>
#include <vector>

struct HardwareSerial {
  std::vector<uint8_t> sent;
  HardwareSerial(int /*uartNr*/ = 0) {}
  void begin(uint32_t /*baud*/, int /*config*/ = 0, int /*rxPin*/ = -1,
             int /*txPin*/ = -1) {}
  void end() {}
  int available() { return 0; }
  int read() { return -1; }
  size_t write(const uint8_t* data, size_t len) {
    sent.insert(sent.end(), data, data + len);
    return len;
  }
  size_t write(uint8_t b) {
    sent.push_back(b);
    return 1;
  }
  void flush() {}
};