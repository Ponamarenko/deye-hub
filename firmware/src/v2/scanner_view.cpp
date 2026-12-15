#include "scanner_view.h"
#include "../diag/RegisterScanner.h"

// One page = 20 rows (must match Table rows(20) in ui_builder.cpp).
static constexpr uint8_t PAGE_ROWS = 20;

String scannerViewPage(uint8_t page) {
  extern RegisterScanner registerScanner;
  const auto& st = registerScanner.getState();
  String out;
  out.reserve(PAGE_ROWS * 96);
  if (!st.results || st.currentIndex == 0) {
    out = "—;—;—;—;сканирование не запускалось\n";
    return out;
  }
  size_t start = (size_t)page * PAGE_ROWS;
  if (start >= st.currentIndex) start = 0;
  size_t end = start + PAGE_ROWS;
  if (end > st.currentIndex) end = st.currentIndex;
  for (size_t i = start; i < end; i++) {
    const auto& r = st.results[i];
    char addr[10];
    snprintf(addr, sizeof(addr), "0x%04X", r.addr);
    out += addr;
    out += ';';
    out += r.name ? r.name : "—";
    out += ';';
    if (r.success) {
      String raw;
      for (uint8_t j = 0; j < r.count && j < 8; j++) {
        if (j) raw += ',';
        raw += String(r.rawValue[j]);
      }
      out += raw;
      out += ';';
      float v = isnan(r.calculatedValue) ? r.scaledValue : r.calculatedValue;
      out += isnan(v) ? "—" : String(v, 3);
      out += ';';
      out += r.unit ? r.unit : "";
    } else {
      out += "—;—;—;";
      out += r.error.c_str();
    }
    out += '\n';
  }
  return out;
}

String scannerViewProgress() {
  extern RegisterScanner registerScanner;
  const auto& st = registerScanner.getState();
  String s = String(st.currentIndex) + " / " + String(st.totalRegisters);
  s += " (OK " + String(st.successCount) + ", FAIL " + String(st.failCount) + ")";
  if (st.linkUnhealthy) s += " · link_unhealthy";
  return s;
}
