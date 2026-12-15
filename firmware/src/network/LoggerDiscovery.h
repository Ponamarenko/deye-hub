#pragma once
#include <Arduino.h>
#include <vector>

namespace LoggerDiscovery {
struct Result {
  bool found=false;
  String ip;
  String mac;
  uint32_t sn=0;
  String inverterSerial;
  String version;
  String source;
  bool identityVerified=false;
  uint8_t replies=0;
  String error;
};
struct ProbeResult { bool ok=false; int err=0; uint32_t ms=0; };
struct ScanDiagnostics {
  String subnet;
  std::vector<String> openPorts;
  size_t scanned=0,total=0;
  int batchSize=4;
  uint32_t socketErrors=0,durationMs=0;
  String result="idle";
};

// TCP/8899 sweep plus an optional UDP/48899 broadcast probe (Solarman
// WIFIKIT). The probe only adds candidates; every candidate is still
// verified through the shared transport before anything is applied.
// The caller supplies STA IP/mask/gateway; scan is exactly the local /24.
std::vector<String> scanTcpCandidates(const String& localIp,const String& subnetMask,
                                      const String& gateway,volatile bool* cancel=nullptr,
                                      const String& savedIp=String(), ScanDiagnostics* diag=nullptr);
// UDP broadcast probe: sends WIFIKIT-214028-READ to the subnet broadcast
// address (port 48899) and parses "IP,MAC,SN" replies.
std::vector<Result> discoverUdp(uint16_t timeoutMs=2500);
std::vector<Result> discoverAll(uint32_t timeoutMs=20000,const String& knownIp=String());
Result discover(uint32_t timeoutMs=20000,const String& knownIp=String());
ProbeResult probe(const String& ip,uint16_t port=8899,uint32_t timeoutMs=400);
// HTTP identity of the logger itself (/status.html cover_mid/webdata_sn).
// Fills out.sn/out.inverterSerial; returns true only with a valid numeric SN.
bool fetchHttpIdentity(const String& ip, Result& out);
} // namespace LoggerDiscovery
