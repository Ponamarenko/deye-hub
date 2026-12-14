#pragma once
#include <Arduino.h>

// Build one page of the scanner table as CSV "addr;name;raw;value;status\n".
// Reads directly from the scanner's PSRAM buffer — never copies the whole scan.
String scannerViewPage(uint8_t page);
String scannerViewProgress();
