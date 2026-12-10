#include "LoggerDiscovery.h"
#include "../../include/SubnetScanPlan.h"
#include <WiFi.h>
#include <lwip/sockets.h>
#include <esp_task_wdt.h>

namespace LoggerDiscovery {
namespace {
constexpr uint16_t DATA_PORT=8899;
constexpr int TCP_BATCH=16;
constexpr uint32_t CONNECT_TIMEOUT_MS=400;
constexpr uint32_t SCAN_BUDGET_MS=20000;

int startConnect(uint32_t ip,uint16_t port) {
  int fd=lwip_socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
  if(fd<0) return -1;
  if(fd>=FD_SETSIZE){lwip_close(fd);return -1;}
  int flags=lwip_fcntl(fd,F_GETFL,0);
  lwip_fcntl(fd,F_SETFL,flags|O_NONBLOCK);
  sockaddr_in addr{};
  addr.sin_family=AF_INET; addr.sin_port=htons(port);
  addr.sin_addr.s_addr=htonl(ip);
  int rc=lwip_connect(fd,reinterpret_cast<sockaddr*>(&addr),sizeof(addr));
  if(rc==0) return fd;
  if(errno!=EINPROGRESS){lwip_close(fd);return -1;}
  return fd;
}
bool connectOk(int fd) {
  int err=0; socklen_t len=sizeof(err);
  if(lwip_getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&len)!=0||err!=0)return false;
  sockaddr_in peer{}; socklen_t peerLen=sizeof(peer);
  return lwip_getpeername(fd,reinterpret_cast<sockaddr*>(&peer),&peerLen)==0;
}
bool parseIp(const String& s,uint32_t& out) {
  return autoconfig::parseIPv4(std::string(s.c_str()),out);
}
}
std::vector<String> scanTcpCandidates(const String& localIp,const String& subnetMask,
                                      const String& gateway,volatile bool* cancel) {
  std::vector<String> found;
  const auto plan=autoconfig::makeSubnetPlan(std::string(localIp.c_str()),
      std::string(subnetMask.c_str()),std::string(gateway.c_str()));
  if(!plan.valid){Serial.printf("AutoConfig: subnet rejected: %s\n",plan.error.c_str());return found;}
  const uint32_t started=millis();
  size_t next=0;
  while(next<plan.hosts.size() && millis()-started<SCAN_BUDGET_MS) {
    if(cancel && *cancel) break;
    int fds[TCP_BATCH]; uint32_t ips[TCP_BATCH]; int n=0;
    while(n<TCP_BATCH && next<plan.hosts.size()) {
      if(cancel && *cancel) break;
      const uint32_t ip=plan.hosts[next++];
      int fd=startConnect(ip,DATA_PORT);
      if(fd<0) continue;
      fds[n]=fd; ips[n]=ip; ++n;
    }
    if(n==0) { esp_task_wdt_reset(); vTaskDelay(1); continue; }
    fd_set writable; FD_ZERO(&writable); int maxFd=-1;
    for(int i=0;i<n;i++){FD_SET(fds[i],&writable);if(fds[i]>maxFd)maxFd=fds[i];}
    timeval tv{}; tv.tv_sec=0; tv.tv_usec=CONNECT_TIMEOUT_MS*1000;
    const int ready=lwip_select(maxFd+1,nullptr,&writable,nullptr,&tv);
    if(ready>0) {
      for(int i=0;i<n;i++) if(FD_ISSET(fds[i],&writable)&&connectOk(fds[i])) {
        const String ip=autoconfig::formatIPv4(ips[i]).c_str();
        found.push_back(ip);
        Serial.printf("AutoConfig: TCP/8899 candidate %s\n",ip.c_str());
      }
    }
    for(int i=0;i<n;i++)lwip_close(fds[i]);
    esp_task_wdt_reset();
    vTaskDelay(1);
  }
  Serial.printf("AutoConfig: TCP scan finished candidates=%u elapsed=%lu ms cancelled=%u\n",
      (unsigned)found.size(),(unsigned long)(millis()-started),(cancel&&*cancel)?1:0);
  return found;
}
std::vector<Result> discoverAll(uint32_t,const String&) {
  std::vector<Result> out;
  if(WiFi.status()!=WL_CONNECTED)return out;
  auto ips=scanTcpCandidates(WiFi.localIP().toString(),WiFi.subnetMask().toString(),
                             WiFi.gatewayIP().toString());
  for(const auto& ip:ips){Result r;r.found=true;r.ip=ip;r.source="tcp8899";out.push_back(r);}
  return out;
}
Result discover(uint32_t timeoutMs,const String& knownIp) {
  Result r; auto all=discoverAll(timeoutMs,knownIp);
  if(!all.empty())return all.front();
  r.error="No TCP/8899 candidates"; return r;
}
ProbeResult probe(const String& ip,uint16_t port,uint32_t timeoutMs) {
  ProbeResult r; const uint32_t start=millis(); uint32_t addr=0;
  if(!parseIp(ip,addr)){r.err=EINVAL;return r;}
  int fd=startConnect(addr,port);
  if(fd<0){r.err=errno?errno:EIO;r.ms=millis()-start;return r;}
  fd_set set;FD_ZERO(&set);FD_SET(fd,&set);
  timeval tv{};tv.tv_sec=timeoutMs/1000;tv.tv_usec=(timeoutMs%1000)*1000;
  const int ready=lwip_select(fd+1,nullptr,&set,nullptr,&tv);
  r.ok=ready>0&&connectOk(fd);r.err=r.ok?0:(ready==0?ETIMEDOUT:EHOSTUNREACH);
  lwip_close(fd);r.ms=millis()-start;return r;
}
} // namespace LoggerDiscovery
