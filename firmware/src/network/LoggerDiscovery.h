#pragma once

#include <Arduino.h>
#include <vector>

// Auto-discovery of Solarman / Wi-Fi loggers on the local network.
//
// Every logger (HF-A11 / WIFIKIT module) listens on UDP 48899 and answers a
// broadcast with "IP,MAC,SN". That is how the vendor app and ha-solarman find
// an inverter without asking the user for an IP address.
namespace LoggerDiscovery {

struct Result {
  bool found = false;
  String ip;        // e.g. "192.168.1.57"
  String mac;       // e.g. "AC:CF:23:1A:2B:3C"
  uint32_t sn = 0;  // logger serial used in the Solarman V5 header
  String inverterSerial;
  String version;    // firmware version returned by UDP 6021 AT+YZVER
  String source;     // udp48899, udp6021, or tcp8899 candidate
  bool identityVerified = false; // true only after /status.html cover_mid validation
  uint8_t replies = 0;
  String error;
};

// Broadcasts both known probe strings and waits up to timeoutMs for a reply.
// Must be called with Wi-Fi connected; returns found == false otherwise.
Result discover(uint32_t timeoutMs = 3000, const String& knownIp = String());

// Like discover(), but returns every logger that answered. When knownIp is not
// empty, that address is checked first (the logger already in the config).
std::vector<Result> discoverAll(uint32_t timeoutMs = 3000,
                                const String& knownIp = String());

// One TCP connect to a single address, for diagnostics. No subnet walk.
struct ProbeResult {
  bool ok = false;
  int err = 0;  // errno of the failed connect, ETIMEDOUT when it never answered
  uint32_t ms = 0;
};

ProbeResult probe(const String& ip, uint16_t port = 8899, uint32_t timeoutMs = 3000);

}  // namespace LoggerDiscovery
