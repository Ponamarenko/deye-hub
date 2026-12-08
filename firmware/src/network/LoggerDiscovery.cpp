#include "LoggerDiscovery.h"

#include <WiFi.h>
#include <WiFiUdp.h>

namespace LoggerDiscovery {

namespace {

constexpr uint16_t DISCOVERY_PORT = 48899;
const char* PROBES[] = {"WIFIKIT-214028-READ", "HF-A11ASSISTHREAD"};

// Broadcast addresses to try: limited broadcast plus the subnet broadcast of
// the current lease (some APs drop 255.255.255.255).
void collectBroadcasts(IPAddress out[2], uint8_t& count) {
  count = 0;
  out[count++] = IPAddress(255, 255, 255, 255);

  IPAddress local = WiFi.localIP();
  IPAddress mask = WiFi.subnetMask();
  if ((uint32_t)local != 0 && (uint32_t)mask != 0) {
    IPAddress bcast;
    for (int i = 0; i < 4; i++) {
      bcast[i] = (uint8_t)(local[i] | (uint8_t)~mask[i]);
    }
    if (bcast != out[0]) out[count++] = bcast;
  }
}

bool parseReply(const String& line, Result& res) {
  // "192.168.1.57,ACCF231A2B3C,1234567890"
  int c1 = line.indexOf(',');
  if (c1 <= 0) return false;
  int c2 = line.indexOf(',', c1 + 1);
  if (c2 <= c1) return false;

  String ip = line.substring(0, c1);
  ip.trim();
  String mac = line.substring(c1 + 1, c2);
  mac.trim();
  String snStr = line.substring(c2 + 1);
  int extra = snStr.indexOf(',');
  if (extra >= 0) snStr = snStr.substring(0, extra);
  snStr.trim();

  // Validate the IP (four dot-separated numbers).
  int dots = 0;
  for (size_t i = 0; i < ip.length(); i++) {
    if (ip[i] == '.') dots++;
    else if (!isDigit(ip[i])) return false;
  }
  if (dots != 3) return false;

  // Validate SN (decimal, fits uint32).
  if (snStr.isEmpty() || snStr.length() > 10) return false;
  for (size_t i = 0; i < snStr.length(); i++) {
    if (!isDigit(snStr[i])) return false;
  }
  uint64_t sn = strtoull(snStr.c_str(), nullptr, 10);
  if (sn == 0 || sn > 0xFFFFFFFFULL) return false;

  res.ip = ip;
  res.mac = mac;
  res.sn = (uint32_t)sn;
  res.found = true;
  return true;
}

}  // namespace

Result discover(uint32_t timeoutMs) {
  Result res;
  if (WiFi.status() != WL_CONNECTED) {
    res.error = "WiFi not connected";
    return res;
  }

  WiFiUDP udp;
  if (!udp.begin(0)) {  // ephemeral local port
    res.error = "UDP begin failed";
    return res;
  }

  IPAddress targets[2];
  uint8_t targetCount = 0;
  collectBroadcasts(targets, targetCount);

  for (uint8_t t = 0; t < targetCount; t++) {
    for (const char* probe : PROBES) {
      udp.beginPacket(targets[t], DISCOVERY_PORT);
      udp.write((const uint8_t*)probe, strlen(probe));
      udp.endPacket();
    }
  }
  Serial.printf("LoggerDiscovery: probes sent to %u address(es), waiting %u ms\n",
                (unsigned)targetCount, (unsigned)timeoutMs);

  const uint32_t start = millis();
  char buf[160];
  while (millis() - start < timeoutMs) {
    int size = udp.parsePacket();
    if (size > 0) {
      int len = udp.read(buf, sizeof(buf) - 1);
      if (len > 0) {
        buf[len] = '\0';
        String payload(buf);
        // A logger may append a second line; take the first that parses.
        int nl = 0;
        while (nl < (int)payload.length()) {
          int next = payload.indexOf('\n', nl);
          String line = (next < 0) ? payload.substring(nl) : payload.substring(nl, next);
          line.trim();
          if (!line.isEmpty()) {
            res.replies++;
            if (!res.found && parseReply(line, res)) {
              Serial.printf("LoggerDiscovery: found %s (SN %u, MAC %s)\n",
                            res.ip.c_str(), (unsigned)res.sn, res.mac.c_str());
            }
          }
          if (next < 0) break;
          nl = next + 1;
        }
      }
    }
    delay(20);
  }

  udp.stop();
  if (!res.found) res.error = "No logger answered on UDP 48899";
  return res;
}

}  // namespace LoggerDiscovery
