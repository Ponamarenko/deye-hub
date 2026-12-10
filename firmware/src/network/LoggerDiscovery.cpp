#include "LoggerDiscovery.h"

#include <WiFi.h>
#include <WiFiUdp.h>
#include <lwip/sockets.h>

namespace LoggerDiscovery {

namespace {

constexpr uint16_t DISCOVERY_PORT = 48899;
constexpr uint16_t DATA_PORT = 8899;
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
  res.found = true;
  return true;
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
      Result r;
      r.found = true;
      r.ip = knownIp;
      Serial.printf("LoggerDiscovery: configured logger %s answered on TCP %u\n",
                    knownIp.c_str(), (unsigned)DATA_PORT);
      out.push_back(r);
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
      r.ip = ipStr;  // SN stays 0: the transport learns it from the first reply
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

  bool any = false;
  for (auto& e : out) if (e.found) { any = true; break; }
  if (!any) {
    out.clear();
    sweptHosts = 0;
    openedSockets = 0;
    Serial.println("LoggerDiscovery: no UDP reply, sweeping TCP 8899");
    sweepTcp(out, knownIp);
    Serial.printf("LoggerDiscovery: TCP sweep done, %u hosts, %u sockets, %u found\n",
                  (unsigned)sweptHosts, (unsigned)openedSockets, (unsigned)out.size());
  }

  if (out.empty()) {
    Result r;
    char msg[96];
    snprintf(msg, sizeof(msg),
             "No logger answered on UDP 48899 or TCP 8899 (%u hosts, %u sockets)",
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
