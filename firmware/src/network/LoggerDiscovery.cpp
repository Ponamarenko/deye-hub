#include "LoggerDiscovery.h"

#include <WiFi.h>
#include <WiFiUdp.h>
#include <WiFiClient.h>
#include <lwip/sockets.h>

namespace LoggerDiscovery {

namespace {

constexpr uint16_t DISCOVERY_PORT = 48899;
constexpr uint16_t DATA_PORT = 8899;
constexpr uint16_t YZ_VERSION_PORT = 6021;
constexpr uint32_t YZ_VERSION_WINDOW_MS = 1800;
constexpr uint32_t STATUS_HTTP_TIMEOUT_MS = 1400;
const char* PROBES[] = {"WIFIKIT-214028-READ", "HF-A11ASSISTHREAD"};

// TCP sweep pacing: several sockets connect at once, one select per round.
// A weak Wi-Fi link (the test board hears the router at -76 dBm) needs more
// than 200 ms for ARP and the TCP handshake, so one round is longer now.
constexpr int TCP_BATCH = 8;
constexpr uint32_t TCP_ROUND_MS = 500;
constexpr uint32_t TCP_HINT_MS = 1500;

// Sweep counters: they go into the error text, so a field report is useful.
uint16_t sweptHosts = 0;
uint8_t openedSockets = 0;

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
  res.source = "udp48899";
  res.identityVerified = true;
  res.found = true;
  return true;
}


bool parseVersionReply(const String& payload, String& version) {
  String value = payload;
  value.trim();
  if (!value.startsWith("+ok=") || value.length() <= 4 || value.length() > 100) return false;
  value = value.substring(4);
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value[i];
    if (!(isAlphaNumeric(c) || c == '.' || c == '_' || c == '-')) return false;
  }
  version = value;
  return true;
}

// The status page contains both HTML element IDs and JavaScript variables with
// the same names. Skip non-assignment occurrences (for example id="cover_mid")
// and keep searching until the actual var/attribute assignment is found.
String htmlValue(const String& body, const char* key) {
  const int keyLength = strlen(key);
  int searchFrom = 0;
  while (searchFrom < (int)body.length()) {
    int at = body.indexOf(key, searchFrom);
    if (at < 0) break;
    int valueAt = at + keyLength;
    searchFrom = valueAt;

    const bool leftBoundary = at == 0 ||
        !((body[at - 1] >= 'a' && body[at - 1] <= 'z') ||
          (body[at - 1] >= 'A' && body[at - 1] <= 'Z') ||
          (body[at - 1] >= '0' && body[at - 1] <= '9') || body[at - 1] == '_');
    const bool rightBoundary = valueAt >= (int)body.length() ||
        !((body[valueAt] >= 'a' && body[valueAt] <= 'z') ||
          (body[valueAt] >= 'A' && body[valueAt] <= 'Z') ||
          (body[valueAt] >= '0' && body[valueAt] <= '9') || body[valueAt] == '_');
    if (!leftBoundary || !rightBoundary) continue;

    while (valueAt < (int)body.length() &&
           (body[valueAt] == ' ' || body[valueAt] == '\t' ||
            body[valueAt] == '\r' || body[valueAt] == '\n')) ++valueAt;
    // Accept JavaScript assignments and object/JSON properties.
    if (valueAt >= (int)body.length() ||
        (body[valueAt] != '=' && body[valueAt] != ':')) continue;
    ++valueAt;
    while (valueAt < (int)body.length() &&
           (body[valueAt] == ' ' || body[valueAt] == '\t' ||
            body[valueAt] == '\r' || body[valueAt] == '\n')) ++valueAt;
    if (valueAt >= (int)body.length()) continue;

    const char first = body[valueAt];
    if (first == '"' || first == '\'') {
      const int end = body.indexOf(first, valueAt + 1);
      if (end < 0 || end - valueAt > 129) continue;
      return body.substring(valueAt + 1, end);
    }

    int end = valueAt;
    while (end < (int)body.length() && body[end] != ';' &&
           body[end] != ' ' && body[end] != '\r' && body[end] != '\n' &&
           body[end] != '<' && body[end] != ',') ++end;
    if (end > valueAt && end - valueAt <= 128) return body.substring(valueAt, end);
  }
  return String();
}

String requestStatusPage(const String& ip, const char* path, bool useFactoryAuth) {
  WiFiClient client;
  client.setTimeout(STATUS_HTTP_TIMEOUT_MS);
  if (!client.connect(ip.c_str(), 80, STATUS_HTTP_TIMEOUT_MS)) return String();
  client.print(String("GET ") + path + " HTTP/1.0\r\nHost: " + ip +
               (useFactoryAuth ? "\r\nAuthorization: Basic YWRtaW46YWRtaW4=" : "") +
               "\r\nAccept: text/html,*/*\r\nAccept-Encoding: identity" +
               "\r\nConnection: close\r\n\r\n");
  String response;
  response.reserve(8192);
  constexpr size_t MAX_STATUS_RESPONSE = 24576;
  const uint32_t start = millis();
  while ((client.connected() || client.available()) && millis() - start < STATUS_HTTP_TIMEOUT_MS) {
    while (client.available() && response.length() < MAX_STATUS_RESPONSE) response += (char)client.read();
    if (response.length() >= MAX_STATUS_RESPONSE) break;
    delay(1);
  }
  client.stop();
  return response;
}

bool hasBasicChallenge(const String& response) {
  if (!response.startsWith("HTTP/1.0 401") && !response.startsWith("HTTP/1.1 401")) return false;
  const int headerEnd = response.indexOf("\r\n\r\n");
  if (headerEnd <= 0) return false;
  String headers = response.substring(0, headerEnd);
  headers.toLowerCase();
  return headers.indexOf("www-authenticate: basic") >= 0;
}

bool verifyStatusPage(Result& result, bool useFactoryAuth) {
  const char* paths[] = {"/status.html", "/index_cn.html", "/"};
  for (const char* path : paths) {
    String response = requestStatusPage(result.ip, path, useFactoryAuth);
    // For unconfigured TCP candidates, credentials are sent only after an
    // explicit Basic challenge from that same host and path.
    if (!useFactoryAuth && hasBasicChallenge(response)) {
      response = requestStatusPage(result.ip, path, true);
    }
    if (!response.startsWith("HTTP/1.0 200") && !response.startsWith("HTTP/1.1 200")) continue;
    const int split = response.indexOf("\r\n\r\n");
    if (split < 0) continue;
    const String body = response.substring(split + 4);
    String serialText = htmlValue(body, "cover_mid");
    if (serialText.isEmpty() || serialText.length() > 10) continue;
    bool numeric = true;
    for (size_t i = 0; i < serialText.length(); ++i) {
      if (!isDigit(serialText[i])) { numeric = false; break; }
    }
    if (!numeric) continue;
    const uint64_t serial = strtoull(serialText.c_str(), nullptr, 10);
    if (serial == 0 || serial > 0xFFFFFFFFULL) continue;
    result.sn = (uint32_t)serial;
    result.mac = htmlValue(body, "cover_sta_mac");
    result.inverterSerial = htmlValue(body, "webdata_sn");
    result.identityVerified = true;
    Serial.printf("LoggerDiscovery: identity verified at %s%s SN=%u MAC=%s\n",
                  result.ip.c_str(), path, (unsigned)result.sn, result.mac.c_str());
    return true;
  }
  return false;
}

void discoverYzVersion(std::vector<Result>& out) {
  WiFiUDP udp;
  if (!udp.begin(0)) {
    Serial.println("LoggerDiscovery: cannot bind ephemeral UDP socket for port 6021");
    return;
  }
  IPAddress local = WiFi.localIP();
  IPAddress mask = WiFi.subnetMask();
  IPAddress broadcast(255, 255, 255, 255);
  if ((uint32_t)local != 0 && (uint32_t)mask != 0) {
    IPAddress directed;
    for (int i = 0; i < 4; ++i) directed[i] = (uint8_t)(local[i] | (uint8_t)~mask[i]);
    if (directed != broadcast) {
      udp.beginPacket(directed, YZ_VERSION_PORT);
      udp.write((const uint8_t*)"AT+YZVER", 8);
      udp.endPacket();
    }
  }
  udp.beginPacket(broadcast, YZ_VERSION_PORT);
  udp.write((const uint8_t*)"AT+YZVER", 8);
  udp.endPacket();
  Serial.printf("LoggerDiscovery: sent AT+YZVER to UDP %u\n", (unsigned)YZ_VERSION_PORT);
  std::vector<Result> candidates;
  const uint32_t started = millis();
  while (millis() - started < YZ_VERSION_WINDOW_MS) {
    int packetSize = udp.parsePacket();
    if (packetSize > 0) {
      char packet[130];
      const int count = udp.read(packet, sizeof(packet) - 1);
      if (count > 0) {
        packet[count] = '\0';
        String version;
        IPAddress sender = udp.remoteIP();
        if (udp.remotePort() == YZ_VERSION_PORT && parseVersionReply(String(packet), version)) {
          const String ip = sender.toString();
          bool duplicate = false;
          for (const auto& old : out) if (old.found && old.ip == ip) duplicate = true;
          if (!duplicate) {
            Result candidate;
            candidate.found = true;
            candidate.ip = ip;
            candidate.version = version;
            candidate.source = "udp6021";
            candidates.push_back(candidate);
          }
        }
      }
    } else {
      delay(10);
    }
  }
  udp.stop();
  // Collect all broadcast replies before making any blocking HTTP identity checks.
  // Otherwise the first slow status page could hide other loggers in the same LAN.
  for (auto& candidate : candidates) {
    // Probe without credentials first; retry with factory credentials only after HTTP Basic 401.
    candidate.identityVerified = verifyStatusPage(candidate, false);
    Serial.printf("LoggerDiscovery: UDP 6021 candidate %s fw=%s identity=%s MAC=%s SN=%u\n",
                  candidate.ip.c_str(), candidate.version.c_str(),
                  candidate.identityVerified ? "verified" : "unverified",
                  candidate.mac.c_str(), (unsigned)candidate.sn);
    out.push_back(candidate);
  }
}

// Non-blocking connect to one host. Returns the socket, or -1 when the host
// refused at once (no route, closed port).
int startConnect(const IPAddress& ip, uint16_t port) {
  int fd = lwip_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (fd < 0) return -1;
  if (fd >= FD_SETSIZE) {  // select() cannot watch it
    lwip_close(fd);
    return -1;
  }
  lwip_fcntl(fd, F_SETFL, O_NONBLOCK);

  sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = (uint32_t)ip;

  int r = lwip_connect(fd, (struct sockaddr*)&addr, sizeof(addr));
  if (r == 0) return fd;
  if (errno != EINPROGRESS) {
    lwip_close(fd);
    return -1;
  }
  return fd;
}

bool connectOk(int fd) {
  int err = 0;
  socklen_t len = sizeof(err);
  if (lwip_getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) != 0 || err != 0) {
    return false;
  }
  // SO_ERROR alone is not enough here: ask for the peer address. It fails when
  // the handshake did not finish.
  sockaddr_in peer;
  socklen_t peerLen = sizeof(peer);
  return lwip_getpeername(fd, (struct sockaddr*)&peer, &peerLen) == 0;
}

bool selectWritable(int fd, uint32_t timeoutMs) {
  fd_set set;
  FD_ZERO(&set);
  FD_SET(fd, &set);
  timeval tv;
  tv.tv_sec = timeoutMs / 1000;
  tv.tv_usec = (timeoutMs % 1000) * 1000;
  return lwip_select(fd + 1, nullptr, &set, nullptr, &tv) > 0;
}

// Connect to one address and wait for the handshake.
bool probeHost(const IPAddress& ip, uint32_t timeoutMs) {
  int fd = startConnect(ip, DATA_PORT);
  if (fd < 0) return false;
  openedSockets++;
  bool ok = selectWritable(fd, timeoutMs) && connectOk(fd);
  lwip_close(fd);
  return ok;
}

// The LSW5 with firmware 5406 (and other newer loggers) close UDP 48899, so the
// broadcast probe never answers. They always keep the Solarman V5 data port
// open, because that is the port used for polling. A TCP connect to 8899 across
// the local /24 therefore finds them. Six sockets connect at the same time, so
// a full sweep takes about 8 seconds instead of minutes.
void sweepTcp(std::vector<Result>& out, const String& knownIp) {
  IPAddress local = WiFi.localIP();
  if ((uint32_t)local == 0) return;

  // The configured logger goes first: one connect, no subnet walk. The transport
  // may already hold that address, so this also finds a busy logger without a
  // full sweep.
  if (!knownIp.isEmpty()) {
    IPAddress hint;
    if (hint.fromString(knownIp) && (uint32_t)hint != 0 && probeHost(hint, TCP_HINT_MS)) {
      bool duplicate = false;
      for (const auto& old : out) if (old.found && old.ip == knownIp) duplicate = true;
      if (!duplicate) {
        Result r;
        r.found = true;
        r.ip = knownIp;
        r.source = "tcp8899";
        // The configured logger's web UI may be open; never send credentials unless challenged.
        r.identityVerified = verifyStatusPage(r, false);
        Serial.printf("LoggerDiscovery: configured logger %s answered on TCP %u\n",
                      knownIp.c_str(), (unsigned)DATA_PORT);
        out.push_back(r);
      }
    }
  }

  const uint8_t self = local[3];
  int next = 1;
  int fd[TCP_BATCH];
  uint8_t hostOf[TCP_BATCH];

  while (next <= 254) {
    int n = 0;
    while (n < TCP_BATCH && next <= 254) {
      uint8_t h = (uint8_t)next++;
      if (h == self) continue;
      sweptHosts++;
      IPAddress ip(local[0], local[1], local[2], h);
      int f = startConnect(ip, DATA_PORT);
      if (f < 0) continue;
      openedSockets++;
      fd[n] = f;
      hostOf[n] = h;
      n++;
    }
    if (n == 0) break;

    fd_set set;
    FD_ZERO(&set);
    int maxFd = -1;
    for (int i = 0; i < n; i++) {
      FD_SET(fd[i], &set);
      if (fd[i] > maxFd) maxFd = fd[i];
    }
    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = TCP_ROUND_MS * 1000;
    int ready = lwip_select(maxFd + 1, nullptr, &set, nullptr, &tv);

    for (int i = 0; i < n; i++) {
      bool ok = false;
      if (ready > 0 && FD_ISSET(fd[i], &set)) ok = connectOk(fd[i]);
      lwip_close(fd[i]);
      if (!ok) continue;

      IPAddress ip(local[0], local[1], local[2], hostOf[i]);
      String ipStr = ip.toString();
      bool dup = false;
      for (auto& e : out) {
        if (e.found && e.ip == ipStr) { dup = true; break; }
      }
      if (dup) continue;

      Result r;
      r.found = true;
      r.ip = ipStr;  // TCP reachability only; logger identity is not yet verified
      r.source = "tcp8899";
      r.identityVerified = verifyStatusPage(r, false);
      Serial.printf("LoggerDiscovery: %s answered on TCP %u\n",
                    ipStr.c_str(), (unsigned)DATA_PORT);
      out.push_back(r);
    }
    delay(1);  // feed the task watchdog between rounds
  }
}

}  // namespace

std::vector<Result> discoverAll(uint32_t timeoutMs, const String& knownIp) {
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

  // Run all discovery paths even when one protocol already answered. A LAN may
  // contain a mix of older 48899 loggers and newer 6021 devices.
  discoverYzVersion(out);
  sweptHosts = 0;
  openedSockets = 0;
  Serial.println("LoggerDiscovery: running TCP 8899 identity-aware fallback sweep");
  sweepTcp(out, knownIp);
  Serial.printf("LoggerDiscovery: TCP sweep done, %u hosts, %u sockets, %u total candidates\n",
                (unsigned)sweptHosts, (unsigned)openedSockets, (unsigned)out.size());

  if (out.empty()) {
    Result r;
    char msg[96];
    snprintf(msg, sizeof(msg),
             "No logger answered on UDP 48899, UDP 6021 or TCP 8899 (%u hosts, %u sockets)",
             (unsigned)sweptHosts, (unsigned)openedSockets);
    r.error = msg;
    out.push_back(r);
  }
  return out;
}

ProbeResult probe(const String& ip, uint16_t port, uint32_t timeoutMs) {
  ProbeResult res;
  const uint32_t start = millis();

  IPAddress addr;
  if (!addr.fromString(ip) || (uint32_t)addr == 0) {
    res.err = EINVAL;
    return res;
  }

  int fd = startConnect(addr, port);
  if (fd < 0) {
    res.err = errno != 0 ? errno : EIO;
    res.ms = millis() - start;
    return res;
  }

  const bool ready = selectWritable(fd, timeoutMs);
  res.ok = ready && connectOk(fd);
  int err = 0;
  socklen_t len = sizeof(err);
  if (ready && lwip_getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) != 0) err = EIO;
  res.err = res.ok ? 0 : (ready ? err : ETIMEDOUT);
  lwip_close(fd);
  res.ms = millis() - start;
  return res;
}

Result discover(uint32_t timeoutMs, const String& knownIp) {
  auto all = discoverAll(timeoutMs, knownIp);
  for (auto& r : all) if (r.found) return r;
  Result r;
  r.error = all.empty() ? "No logger answered on UDP 48899 or TCP 8899" : all[0].error;
  r.replies = all.empty() ? 0 : all[0].replies;
  return r;
}

}  // namespace LoggerDiscovery
