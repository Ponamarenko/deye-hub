#include "LoggerDiscovery.h"

#include <WiFi.h>
#include <WiFiUdp.h>

namespace LoggerDiscovery {

namespace {

constexpr uint16_t DISCOVERY_PORT = 48899;
const char* PROBES[] = {"WIFIKIT-214028-READ", "HF-A11ASSISTHREAD"};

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

  int dots = 0;
  for (size_t i = 0; i < ip.length(); i++) {
    if (ip[i] == '.') dots++;
    else if (!isDigit(ip[i])) return false;
  }
  if (dots != 3) return false;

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

std::vector<Result> discoverAll(uint32_t timeoutMs) {
  std::vector<Result> out;
  Result res;
  if (WiFi.status() != WL_CONNECTED) {
    res.error = "WiFi not connected";
    out.push_back(res);
    return out;
  }

  WiFiUDP udp;
  if (!udp.begin(48899)) {
    res.error = "UDP begin failed";
    out.push_back(res);
    return out;
  }

  IPAddress targets[2];
  uint8_t targetCount = 0;
  collectBroadcasts(targets, targetCount);

  IPAddress local = WiFi.localIP();
  // Assume a /24 (or at least scan the last octet) for unicast fallback.
  uint8_t b0 = local[0], b1 = local[1], b2 = local[2];

  auto sendProbes = [&]() {
    // Broadcast (works on some networks)
    for (uint8_t t = 0; t < targetCount; t++) {
      for (const char* probe : PROBES) {
        udp.beginPacket(targets[t], DISCOVERY_PORT);
        udp.write((const uint8_t*)probe, strlen(probe));
        udp.endPacket();
      }
    }
    // Unicast fallback: scan the local /24 (or first 254 hosts)
    for (int i = 1; i <= 254; i++) {
      IPAddress ip(b0, b1, b2, (uint8_t)i);
      for (const char* probe : PROBES) {
        udp.beginPacket(ip, DISCOVERY_PORT);
        udp.write((const uint8_t*)probe, strlen(probe));
        udp.endPacket();
      }
    }
  };

  sendProbes();
  Serial.printf("LoggerDiscovery: probes sent to %u address(es), waiting %u ms\n",
                (unsigned)targetCount, (unsigned)timeoutMs);

  const uint32_t start = millis();
  uint32_t lastProbe = start;
  char buf[160];
  while (millis() - start < timeoutMs) {
    if (millis() - lastProbe >= 1000) {
      sendProbes();
      lastProbe = millis();
    }
    int size = udp.parsePacket();
    if (size > 0) {
      int len = udp.read(buf, sizeof(buf) - 1);
      if (len > 0) {
        buf[len] = '\0';
        String payload(buf);
        int nl = 0;
        while (nl < (int)payload.length()) {
          int next = payload.indexOf('\n', nl);
          String line = (next < 0) ? payload.substring(nl) : payload.substring(nl, next);
          line.trim();
          if (!line.isEmpty()) {
            Result r;
            r.replies = 1;
            if (parseReply(line, r)) {
              bool dup = false;
              for (auto& e : out) if (e.ip == r.ip) { dup = true; break; }
              if (!dup) {
                Serial.printf("LoggerDiscovery: found %s (SN %u, MAC %s)\n",
                              r.ip.c_str(), (unsigned)r.sn, r.mac.c_str());
                out.push_back(r);
              }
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
  if (out.empty()) {
    Result r;
    r.error = "No logger answered on UDP 48899";
    out.push_back(r);
  }
  return out;
}

Result discover(uint32_t timeoutMs) {
  auto all = discoverAll(timeoutMs);
  for (auto& r : all) if (r.found) return r;
  Result r;
  r.error = all.empty() ? "No logger answered on UDP 48899" : all[0].error;
  r.replies = all.empty() ? 0 : all[0].replies;
  return r;
}

}  // namespace LoggerDiscovery
