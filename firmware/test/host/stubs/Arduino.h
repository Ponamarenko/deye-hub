// Minimal host stand-in for the Arduino API, just enough to compile and drive
// SolarmanV5Transport in a unit test. Not a general Arduino emulation.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
using std::max;
using std::min;

#pragma GCC diagnostic ignored "-Wformat-security"
#pragma GCC diagnostic ignored "-Wformat-nonliteral"

struct String : std::string {
  String() {}
  String(const char* s) : std::string(s) {}
  String(const std::string& s) : std::string(s) {}
  String(unsigned v) : std::string(std::to_string(v)) {}
  bool isEmpty() const { return empty(); }
  int indexOf(const char* needle) const { const size_t p = find(needle); return p == npos ? -1 : static_cast<int>(p); }
  String operator+(const String& o) const { return String(std::string(*this) + std::string(o)); }
  String operator+(const char* o) const { return String(std::string(*this) + o); }
  friend String operator+(const char* a, const String& b) {
    return String(std::string(a) + std::string(b));
  }
};

// Everything the firmware prints lands here so tests can assert on it.
static std::string g_serialLog;
struct SerialStub {
  template <class... A> void printf(const char* fmt, A... a) {
    char buf[512];
    snprintf(buf, sizeof(buf), fmt, a...);
    g_serialLog += buf;
  }
  void println(const char* s) { g_serialLog += s; g_serialLog += "\n"; }
  void println(const String& s) { println(s.c_str()); }
};
static SerialStub Serial;

// Virtual clock: vTaskDelay(n) advances time by n ms.
static uint32_t g_nowMs = 0;
inline uint32_t millis() { return g_nowMs; }
inline void vTaskDelay(int ticks) { g_nowMs += static_cast<uint32_t>(ticks); }
#define pdMS_TO_TICKS(x) (x)

// Minimal GPIO/delay stand-ins for RS485Transport host tests.
constexpr int LOW = 0;
constexpr int HIGH = 1;
constexpr int INPUT = 0;
constexpr int OUTPUT = 1;
inline void pinMode(int /*pin*/, int /*mode*/) {}
inline void digitalWrite(int /*pin*/, int /*level*/) {}
inline void delay(unsigned long ms) { g_nowMs += (uint32_t)ms; }
inline void delayMicroseconds(int /*us*/) {}