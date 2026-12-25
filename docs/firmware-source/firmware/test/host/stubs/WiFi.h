// Scripted fake logger behind a WiFiClient look-alike (host tests only).
#pragma once
#include "Arduino.h"
#include <deque>
#include <functional>
#include <vector>

struct FakeLogger {
  bool up = true;
  std::vector<std::vector<uint8_t>> writes;                 // every frame the firmware sent
  std::deque<uint8_t> rx;                                    // bytes already delivered
  std::vector<std::pair<uint32_t, std::vector<uint8_t>>> scheduled;  // (deliver at ms, bytes)
  std::function<void(const std::vector<uint8_t>&)> onWrite;  // scenario script

  void reset() { up = true; writes.clear(); rx.clear(); scheduled.clear(); onWrite = nullptr; }
  void deliverAt(uint32_t atMs, const std::vector<uint8_t>& bytes) { scheduled.push_back({atMs, bytes}); }
  void pump() {
    for (size_t i = 0; i < scheduled.size();) {
      if (scheduled[i].first <= millis()) {
        rx.insert(rx.end(), scheduled[i].second.begin(), scheduled[i].second.end());
        scheduled.erase(scheduled.begin() + static_cast<long>(i));
      } else {
        ++i;
      }
    }
  }
};
static FakeLogger g_logger;

struct WiFiClient {
  bool connected() { return g_logger.up; }
  int available() { g_logger.pump(); return static_cast<int>(g_logger.rx.size()); }
  int read() {
    g_logger.pump();
    if (g_logger.rx.empty()) return -1;
    const int v = g_logger.rx.front(); g_logger.rx.pop_front(); return v;
  }
  int read(uint8_t* dst, size_t n) {
    g_logger.pump();
    size_t got = 0;
    while (got < n && !g_logger.rx.empty()) { dst[got++] = g_logger.rx.front(); g_logger.rx.pop_front(); }
    return static_cast<int>(got);
  }
  size_t write(const uint8_t* data, size_t n) {
    g_logger.writes.emplace_back(data, data + n);
    if (g_logger.onWrite) g_logger.onWrite(g_logger.writes.back());
    return n;
  }
  void flush() {}
  void stop() {}
  bool connect(const char*, int, uint32_t = 0) { return true; }
  void setTimeout(uint32_t) {}
};