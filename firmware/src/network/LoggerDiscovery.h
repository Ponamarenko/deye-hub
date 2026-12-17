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
  std::vector<String> open502;
  std::vector<String> open80;   // hosts with the logger web page (TCP 80) open  // hosts with Modbus TCP 502 open (8899 closed)
  size_t scanned=0,total=0;
  int batchSize=4;
  uint32_t socketErrors=0,durationMs=0;
  String result="idle";
};

// TCP sweep: 8899 (Solarman data port) first, then 502 (Modbus TCP) and
// 80 (logger web page) on hosts where earlier ports stayed closed, plus
// an optional UDP/48899 broadcast probe (Solarman WIFIKIT). An open port
// is NOT proof of an inverter: 8899 candidates are verified through the
// shared transport (V5), 502 candidates by a raw FC03 read
// (verifyRawModbusTcp), 80-only candidates by HTTP identity (SN/MAC).
// The caller supplies STA IP/mask/gateway; scan is exactly the local /24.
std::vector<String> scanTcpCandidates(const String& localIp,const String& subnetMask,
                                      const String& gateway,volatile bool* cancel=nullptr,
                                      const String& savedIp=String(), ScanDiagnostics* diag=nullptr);
struct UdpStats { int sent=0; int received=0; int rejected=0; String lastReject; };
// UDP probe: WIFIKIT-214028-READ to the subnet broadcast address and
// unicast to savedIp (port 48899), replies parsed strictly as
// "IP,MAC,SN" (IPv4, 12 hex MAC, decimal uint32 SN), deduped by MAC.
std::vector<Result> discoverUdp(uint16_t timeoutMs=2500,const String& savedIp=String(),UdpStats* stats=nullptr);
std::vector<Result> discoverAll(uint32_t timeoutMs=20000,const String& knownIp=String());
Result discover(uint32_t timeoutMs=20000,const String& knownIp=String());
ProbeResult probe(const String& ip,uint16_t port=8899,uint32_t timeoutMs=400);
// HTTP identity of the logger itself (/status.html cover_mid/webdata_sn).
// Fills out.sn/out.inverterSerial; returns true only with a valid numeric SN.
bool fetchHttpIdentity(const String& ip, Result& out, const String& user=String("admin"), const String& pass=String("admin"), uint32_t budgetMs=12000);
// Raw Modbus TCP verification read: FC03 slave 1, registers 3..7 ->
// inverter serial (ASCII, high byte first, trailing NUL/space trimmed).
// Short-lived probe connection used only inside the discovery verify loop
// (poller paused by DiscoveryGate, transportMutex held by the caller).
bool verifyRawModbusTcp(const String& ip, uint16_t port, String& serialOut, String& errorOut);
} // namespace LoggerDiscovery
