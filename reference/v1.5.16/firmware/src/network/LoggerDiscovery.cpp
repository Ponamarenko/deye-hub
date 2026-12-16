#include "LoggerDiscovery.h"
#include "../../include/SubnetScanPlan.h"
#include "../../include/LoggerDiscoveryPolicy.h"
#include "../../include/LoggerIdentity.h"
#include "../transport/SolarmanV5Transport.h"
#include "../diag/RegisterDecode.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <lwip/sockets.h>
#include <esp_task_wdt.h>
#include <errno.h>
#include <algorithm>

namespace LoggerDiscovery {
namespace {
constexpr uint16_t DATA_PORT=8899;
constexpr uint32_t CONNECT_TIMEOUT_MS=1000;
struct Pending { int fd=-1; uint32_t ip=0; };
bool pressureError(int e) { return autoconfig::resourceSocketError(e); }
int sdkSocketCeiling() {
#ifdef CONFIG_LWIP_MAX_SOCKETS
  return CONFIG_LWIP_MAX_SOCKETS;
#else
  return 0;
#endif
}
void closeBatch(Pending* p,int n) { for(int i=0;i<n;i++) if(p[i].fd>=0) { lwip_close(p[i].fd); p[i].fd=-1; } }
int startConnect(uint32_t ip,uint16_t port,int& err,bool& socketFailure) {
  socketFailure=false;
  int fd=lwip_socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
  if(fd<0) { err=errno; socketFailure=true; return -1; }
  if(fd>=FD_SETSIZE) { lwip_close(fd); err=EMFILE; socketFailure=true; return -1; }
  int flags=lwip_fcntl(fd,F_GETFL,0);
  if(flags<0 || lwip_fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0) { err=errno; socketFailure=true; lwip_close(fd); return -1; }
  sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_port=htons(port); addr.sin_addr.s_addr=htonl(ip);
  int rc=lwip_connect(fd,reinterpret_cast<sockaddr*>(&addr),sizeof(addr));
  if(rc==0) { err=0; return fd; }
  if(errno!=EINPROGRESS) { err=errno; lwip_close(fd); return -1; }
  err=0; return fd;
}
bool connectOk(int fd,int& err) {
  int soerr=0; socklen_t len=sizeof(soerr);
  if(lwip_getsockopt(fd,SOL_SOCKET,SO_ERROR,&soerr,&len)!=0) { err=errno; return false; }
  if(soerr) { err=soerr; return false; }
  sockaddr_in peer{}; socklen_t peerLen=sizeof(peer);
  if(lwip_getpeername(fd,reinterpret_cast<sockaddr*>(&peer),&peerLen)!=0) { err=errno; return false; }
  err=0; return true;
}
bool parseIp(const String& s,uint32_t& out) { return autoconfig::parseIPv4(std::string(s.c_str()),out); }
}
std::vector<String> scanTcpCandidates(const String& localIp,const String& subnetMask,
                                      const String& gateway,volatile bool* cancel,
                                      const String& savedIp, ScanDiagnostics* diag) {
  std::vector<String> found;
  const auto plan=autoconfig::makeSubnetPlan(std::string(localIp.c_str()),std::string(subnetMask.c_str()),std::string(gateway.c_str()));
  if(!plan.valid) { Serial.printf("AutoConfig stage=subnet_rejected error=%s\n",plan.error.c_str()); if(diag)diag->result="not_found"; return found; }
  const auto hosts=autoconfig::orderScanHosts(plan,std::string(savedIp.c_str()));
  const uint32_t started=millis();
  int batch=autoconfig::initialScanBatch();
  const int ceiling=sdkSocketCeiling();
  uint32_t budget=autoconfig::scanBudgetMs(hosts.size(),batch,CONNECT_TIMEOUT_MS);
  if(diag) { diag->subnet=String(autoconfig::formatIPv4(plan.network).c_str())+"/24"; diag->total=hosts.size(); diag->batchSize=batch; diag->result="started"; }
  Serial.printf("AutoConfig stage=scan_started subnet=%s/24 batch=%d total=%u budget_ms=%lu\n",
    autoconfig::formatIPv4(plan.network).c_str(),batch,(unsigned)hosts.size(),(unsigned long)budget);
  size_t next=0; unsigned cleanStreak=0;
  while(next<hosts.size() && millis()-started<budget) {
    if((cancel&&*cancel)) break;
    size_t batchStart=next;
    Pending pending[6]; int n=0; bool retry=false; size_t retryAt=next;
    while(n<batch && next<hosts.size()) {
      if(cancel&&*cancel) break;
      uint32_t ip=hosts[next]; int err=0; bool socketFailure=false;
      int fd=startConnect(ip,DATA_PORT,err,socketFailure);
      if(fd<0) {
        if(diag && (socketFailure || pressureError(err)))diag->socketErrors++;
        if(pressureError(err)) {
          retry=true; retryAt=batchStart; batch=autoconfig::nextScanBatchAfterPressure(batch); budget=autoconfig::scanBudgetMs(hosts.size(),batch,CONNECT_TIMEOUT_MS);
          Serial.printf("AutoConfig stage=socket_pressure errno=%d batch=%d retry=%s\n",err,batch,autoconfig::formatIPv4(ip).c_str());
          break;
        }
        ++next;
        if(diag)diag->scanned++;
        if(socketFailure) cleanStreak=0;
        else {
          ++cleanStreak;
          if(cleanStreak>=20) { batch=autoconfig::nextScanBatchAfterClean(batch,cleanStreak,ceiling); budget=autoconfig::scanBudgetMs(hosts.size(),batch,CONNECT_TIMEOUT_MS); cleanStreak=0; }
        }
        continue;
      }
      pending[n].fd=fd; pending[n].ip=ip; ++n; ++next;
    }
    if(retry) { closeBatch(pending,n); next=retryAt; vTaskDelay(pdMS_TO_TICKS(200)); continue; }
    if(n==0) { if(cancel&&*cancel)break; esp_task_wdt_reset(); vTaskDelay(1); continue; }
    bool resource=false; size_t resourceIndex=0; int resourceErr=0;
    {
      const uint32_t batchDeadline=millis()+CONNECT_TIMEOUT_MS;
      bool done[6]={false,false,false,false,false,false};
      int unresolved=n;
      while(unresolved>0 && millis()<batchDeadline && !resource){
        fd_set writable; FD_ZERO(&writable); int maxFd=-1;
        for(int i=0;i<n;i++) if(!done[i]){FD_SET(pending[i].fd,&writable);maxFd=std::max(maxFd,pending[i].fd);}
        if(maxFd<0) break;
        uint32_t remain=batchDeadline-millis();
        timeval tv{};tv.tv_sec=remain/1000;tv.tv_usec=(remain%1000)*1000;
        int ready=lwip_select(maxFd+1,nullptr,&writable,nullptr,&tv);
        if(ready<=0) break;
        for(int i=0;i<n && !resource;i++){
          if(done[i] || !FD_ISSET(pending[i].fd,&writable)) continue;
          int err=0; bool ok=connectOk(pending[i].fd,err);
          if(pressureError(err)) { resource=true;resourceIndex=i;resourceErr=err;break; }
          done[i]=true; unresolved--;
          if(ok) {
            String ip=autoconfig::formatIPv4(pending[i].ip).c_str(); found.push_back(ip); if(diag)diag->openPorts.push_back(ip);
            Serial.printf("AutoConfig stage=tcp_candidate ip=%s\n",ip.c_str());
          }
        }
      }
      for(int i=0;i<n;i++){
        if(diag)diag->scanned++;
        ++cleanStreak;
        if(cleanStreak>=20) { batch=autoconfig::nextScanBatchAfterClean(batch,cleanStreak,ceiling);cleanStreak=0; }
      }
    }
    if(resource) {
      if(diag)diag->socketErrors++;
      retryAt=batchStart+resourceIndex;
      closeBatch(pending,n);
      next=retryAt; batch=autoconfig::nextScanBatchAfterPressure(batch); budget=autoconfig::scanBudgetMs(hosts.size(),batch,CONNECT_TIMEOUT_MS);
      Serial.printf("AutoConfig stage=connect_pressure errno=%d batch=%d retry=%s\n",resourceErr,batch,autoconfig::formatIPv4(hosts[retryAt]).c_str());
      vTaskDelay(pdMS_TO_TICKS(200)); continue;
    }
    closeBatch(pending,n);
    if(diag)diag->batchSize=batch;
    esp_task_wdt_reset();vTaskDelay(1);
  }
  // Further ports: 502 (Modbus TCP), then 80 (logger web page) on hosts
  // where earlier ports stayed closed. An open port is only a candidate
  // hint — verification (V5 / raw FC03 / HTTP identity) decides later.
  for (uint16_t extraPort : {(uint16_t)502, (uint16_t)80}) {
    std::vector<uint32_t> hostsX;
    for(uint32_t hip: hosts) {
      String ips=autoconfig::formatIPv4(hip).c_str();
      if(std::find(found.begin(),found.end(),ips)==found.end()) hostsX.push_back(hip);
    }
    const uint32_t budgetX = (extraPort==502) ? 30000 : 20000;
    const uint32_t startX=millis();
    int batchX=6; size_t nextX=0;
    while(nextX<hostsX.size() && millis()-startX<budgetX && !(cancel&&*cancel)) {
      Pending pending[6]; int n=0; bool pressureSeen=false;
      while(n<batchX && nextX<hostsX.size()) {
        const uint32_t hip=hostsX[nextX]; ++nextX;
        int err=0; bool socketFailure=false;
        int fd=startConnect(hip,extraPort,err,socketFailure);
        if(fd<0){ if(diag&&(socketFailure||pressureError(err)))diag->socketErrors++; if(pressureError(err)){ batchX=autoconfig::nextScanBatchAfterPressure(batchX); pressureSeen=true; } continue; }
        pending[n].fd=fd; pending[n].ip=hip; ++n;
      }
      if(n==0){ esp_task_wdt_reset(); vTaskDelay(1); continue; }
      const uint32_t batchDeadline=millis()+500;
      bool done[6]={false,false,false,false,false,false};
      int unresolved=n;
      while(unresolved>0 && millis()<batchDeadline){
        fd_set writable; FD_ZERO(&writable); int maxFd=-1;
        for(int i=0;i<n;i++) if(!done[i]){FD_SET(pending[i].fd,&writable);maxFd=std::max(maxFd,pending[i].fd);}
        if(maxFd<0) break;
        uint32_t remain=batchDeadline-millis();
        timeval tv{};tv.tv_sec=remain/1000;tv.tv_usec=(remain%1000)*1000;
        int ready=lwip_select(maxFd+1,nullptr,&writable,nullptr,&tv);
        if(ready<=0) break;
        for(int i=0;i<n;i++){
          if(done[i] || !FD_ISSET(pending[i].fd,&writable)) continue;
          int err=0; bool ok=connectOk(pending[i].fd,err);
          done[i]=true; unresolved--;
          if(ok && found.size()<12) {
            String ip=autoconfig::formatIPv4(pending[i].ip).c_str(); found.push_back(ip);
            if(diag){ if(extraPort==502) diag->open502.push_back(ip); else diag->open80.push_back(ip); }
            Serial.printf("AutoConfig stage=tcp_candidate ip=%s port=%u\n",ip.c_str(),(unsigned)extraPort);
          }
        }
      }
      closeBatch(pending,n);
      esp_task_wdt_reset();vTaskDelay(pdMS_TO_TICKS(pressureSeen?200:1));
    }
  }
  if(found.empty() && !(cancel&&*cancel)) {
    Serial.printf("AutoConfig stage=scan_retry timeout_ms=1800 hosts=%u\n",(unsigned)hosts.size());
    const uint32_t retryStart=millis();
    for(uint32_t hip: hosts) {
      if((cancel&&*cancel) || millis()-retryStart>60000) break;
      esp_task_wdt_reset();
      ProbeResult pr=probe(autoconfig::formatIPv4(hip).c_str(), DATA_PORT, 1800);
      if(pr.ok) {
        String ip=autoconfig::formatIPv4(hip).c_str(); found.push_back(ip);
        if(diag)diag->openPorts.push_back(ip);
        Serial.printf("AutoConfig stage=tcp_candidate_retry ip=%s\n",ip.c_str());
        if(found.size()>=5) break;
      }
    }
  }
  if(diag) { diag->durationMs=millis()-started; diag->batchSize=batch; diag->result=(cancel&&*cancel)?"cancelled":(found.empty()?"not_found":"found"); }
  Serial.printf("AutoConfig stage=scan_finished candidates=%u scanned=%u/%u socket_errors=%u elapsed_ms=%lu cancelled=%u\n",
    (unsigned)found.size(),diag?(unsigned)diag->scanned:(unsigned)next,(unsigned)hosts.size(),diag?(unsigned)diag->socketErrors:0,
    (unsigned long)(millis()-started),(cancel&&*cancel)?1:0);
  return found;
}
std::vector<Result> discoverAll(uint32_t,const String&) {
  std::vector<Result> out; if(WiFi.status()!=WL_CONNECTED)return out;
  auto ips=scanTcpCandidates(WiFi.localIP().toString(),WiFi.subnetMask().toString(),WiFi.gatewayIP().toString(),nullptr);
  for(const auto& ip:ips){
    Result r;r.ip=ip;r.source="tcp8899";
    Result hr; uint32_t probeSn = 0;
    if (fetchHttpIdentity(ip, hr)) { probeSn = hr.sn; r.sn = hr.sn; r.inverterSerial = hr.inverterSerial; }
    SolarmanV5Transport cand(ip,probeSn,1);cand.setTimeout(5000);cand.setReadOnly(true);
    uint16_t regs[8]={0};bool ok=false;
    for(int round=0;round<3&&!ok;round++) ok=cand.readHoldingRegisters(0,8,regs,8);
    if (cand.getSerial()) r.sn=cand.getSerial();
    { String vs=autoconfig::inverterSerialFromRegisters(regs).c_str(); if (!vs.isEmpty()) r.inverterSerial=vs; }
    r.identityVerified=ok && r.sn!=0 && !r.inverterSerial.isEmpty();
    r.found=r.identityVerified;
    if(!r.found) r.error=cand.getLastError();
    else out.push_back(r);
  }
  return out;
}
Result discover(uint32_t timeoutMs,const String& knownIp) {
  Result r; auto all=discoverAll(timeoutMs,knownIp); if(!all.empty())return all.front();r.error="No TCP/8899 candidates";return r;
}
ProbeResult probe(const String& ip,uint16_t port,uint32_t timeoutMs) {
  ProbeResult r;const uint32_t start=millis();uint32_t addr=0;if(!parseIp(ip,addr)){r.err=EINVAL;return r;}
  int err=0; bool socketFailure=false; int fd=startConnect(addr,port,err,socketFailure);if(fd<0){r.err=err;r.ms=millis()-start;return r;}
  fd_set set;FD_ZERO(&set);FD_SET(fd,&set);timeval tv{};tv.tv_sec=timeoutMs/1000;tv.tv_usec=(timeoutMs%1000)*1000;
  int ready=lwip_select(fd+1,nullptr,&set,nullptr,&tv);r.ok=ready>0&&connectOk(fd,err);r.err=r.ok?0:(ready==0?ETIMEDOUT:(err?err:EHOSTUNREACH));
  lwip_close(fd);r.ms=millis()-start;return r;
}

bool verifyRawModbusTcp(const String& ip, uint16_t port, String& serialOut, String& errorOut) {
  serialOut=""; errorOut="";
  uint32_t addr=0;
  if(!parseIp(ip,addr)){ errorOut="bad ip"; return false; }
  int err=0; bool socketFailure=false;
  int fd=startConnect(addr,port,err,socketFailure);
  if(fd<0){ errorOut="connect failed errno="+String(err); return false; }
  bool ok=false;
  do {
    fd_set set; FD_ZERO(&set); FD_SET(fd,&set);
    timeval tv{}; tv.tv_sec=1; tv.tv_usec=500000;
    int ready=lwip_select(fd+1,nullptr,&set,nullptr,&tv);
    if(ready<=0 || !connectOk(fd,err)){ errorOut="connect timeout/no route"; break; }
    timeval rto{}; rto.tv_sec=1; rto.tv_usec=500000;
    lwip_setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&rto,sizeof(rto));
    lwip_setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&rto,sizeof(rto));
    // Modbus TCP request: FC03, slave/unit 1, registers 3..7 (inverter serial).
    const uint8_t req[12]={0x00,0x01, 0x00,0x00, 0x00,0x06, 0x01, 0x03, 0x00,0x03, 0x00,0x05};
    int sent=0;
    while(sent<12){ int w=lwip_send(fd,req+sent,12-sent,0); if(w<=0){ errorOut="send failed"; break; } sent+=w; }
    if(sent<12) break;
    auto readExact=[&](uint8_t* buf,size_t want)->bool{
      size_t got=0;
      while(got<want){ int r=lwip_recv(fd,buf+got,want-got,0); if(r<=0) return false; got+=(size_t)r; }
      return true;
    };
    uint8_t head[9]={0};
    if(!readExact(head,sizeof(head))){ errorOut="response timeout (header)"; break; }
    const uint16_t txn=((uint16_t)head[0]<<8)|head[1];
    const uint16_t proto=((uint16_t)head[2]<<8)|head[3];
    const uint16_t len=((uint16_t)head[4]<<8)|head[5];
    if(txn!=1 || proto!=0){ errorOut="bad MBAP header"; break; }
    if(head[7]==0x83){
      uint8_t code=0; readExact(&code,1);
      errorOut="Modbus exception "+String(code); break;
    }
    if(head[7]!=0x03 || head[8]!=10 || len!=13){ errorOut="unexpected FC03 response"; break; }
    uint8_t data[10]={0};
    if(!readExact(data,sizeof(data))){ errorOut="response timeout (data)"; break; }
    uint16_t regs[5]={0};
    for(int i=0;i<5;i++) regs[i]=((uint16_t)data[2*i]<<8)|data[2*i+1];
    char buf[32]={0};
    RegisterDecode::asciiU16(regs,5,buf,sizeof(buf));
    // Plausible factory serial: >=4 printable chars, no padding interior.
    String serial=buf; serial.trim();
    bool plausible=serial.length()>=4;
    for(size_t i=0; plausible && i<serial.length(); i++){
      const char c=serial[i];
      plausible = (c>='0'&&c<='9') || (c>='A'&&c<='Z') || (c>='a'&&c<='z');
    }
    if(!plausible){ errorOut="implausible serial '"+serial+"'"; break; }
    serialOut=serial; ok=true;
  } while(false);
  lwip_close(fd);
  return ok;
}

namespace {
String httpGetStatusPage(const String& ip, const String& path, const String& user, const String& pass, int& statusOut) {
  statusOut = 0;
  WiFiClient c;
  c.setTimeout(3);
  if (!c.connect(ip.c_str(), 80)) return String();
  String req = "GET " + path + " HTTP/1.1\r\nHost: " + ip + "\r\nConnection: close\r\n";
  if (user.length() > 0) {
    const String cred = user + ":" + pass;
    static const char* b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    String enc;
    for (size_t i = 0; i < cred.length(); i += 3) {
      const uint8_t a = static_cast<uint8_t>(cred[i]);
      const uint8_t b = (i + 1 < cred.length()) ? static_cast<uint8_t>(cred[i + 1]) : 0;
      const uint8_t c = (i + 2 < cred.length()) ? static_cast<uint8_t>(cred[i + 2]) : 0;
      enc += b64[a >> 2];
      enc += b64[((a & 3) << 4) | (b >> 4)];
      enc += (i + 1 < cred.length()) ? b64[(b & 15) << 2 | (c >> 6)] : '=';
      enc += (i + 2 < cred.length()) ? b64[c & 63] : '=';
    }
    req += "Authorization: Basic " + enc + "\r\n";
  }
  req += "\r\n";
  c.print(req);
  String resp;
  resp.reserve(16384);  // one allocation up-front: no realloc churn/fragmentation
  const uint32_t start = millis();
  char chunk[512];
  while (millis() - start < 3000 && resp.length() < 16384) {
    int avail = c.available();
    if (avail > 0) {
      int want = avail > (int)sizeof(chunk) ? (int)sizeof(chunk) : avail;
      int got = c.read((uint8_t*)chunk, want);
      if (got > 0) resp.concat(chunk, (unsigned)got);
      else if (!c.connected()) break;
    }
    else if (!c.connected()) break;
    else vTaskDelay(pdMS_TO_TICKS(10));
  }
  c.stop();
  if (resp.startsWith("HTTP/")) statusOut = atoi(resp.c_str() + 9);
  return resp;
}
bool parseNumericField(const String& body, const char* key, String& out) {
  int i = body.indexOf(key);
  if (i < 0) return false;
  int gt = body.indexOf('>', i);
  if (gt < 0) return false;
  int j = gt + 1;
  while (j < (int)body.length() && (body[j] == ' ' || body[j] == '\t' || body[j] == '\r' || body[j] == '\n')) j++;
  int s = j;
  while (j < (int)body.length() && body[j] >= '0' && body[j] <= '9') j++;
  if (j <= s) return false;
  out = body.substring(s, j);
  return true;
}
}  // namespace

bool parseQuotedField(const String& body, const char* key, String& out) {
  const int i = body.indexOf(key);
  if (i < 0) return false;
  const int q1 = body.indexOf('"', i);
  if (q1 < 0 || q1 - i > 64) return false;
  const int q2 = body.indexOf('"', q1 + 1);
  if (q2 < 0) return false;
  String v = body.substring(q1 + 1, q2);
  String cleaned;
  for (size_t k = 0; k < v.length(); k++) if (v[k] != '\0') cleaned += v[k];
  cleaned.trim();
  out = cleaned;
  return out.length() > 0;
}

bool fetchHttpIdentity(const String& ip, Result& out, const String& user, const String& pass, uint32_t budgetMs) {
  out.error = "";
  const uint32_t started = millis();
  auto overBudget = [&]() { return millis() - started > budgetMs; };
  struct Cred { String u; String p; };
  std::vector<Cred> creds;
  if (user.length() > 0) creds.push_back({user, pass});
  if (!(user == "admin" && pass == "admin")) creds.push_back({"admin", "admin"});
  const char* paths[] = {"/status.html", "/index_cn.html", "/"};
  bool saw401 = false;
  bool saw200 = false;
  for (const char* path : paths) {
    if (overBudget()) break;
    int status = 0;
    String resp = httpGetStatusPage(ip, path, "", "", status);
    if (status == 0 && !overBudget()) resp = httpGetStatusPage(ip, path, "", "", status);  // one retry on transport failure
    if (status == 401) {
      saw401 = true;
      for (const Cred& cr : creds) {
        if (overBudget()) break;
        resp = httpGetStatusPage(ip, path, cr.u, cr.p, status);
        if (status == 0 && !overBudget()) resp = httpGetStatusPage(ip, path, cr.u, cr.p, status);
        if (status == 200) break;
        if (status == 401) saw401 = true;
      }
    }
    if (status != 200) continue;
    saw200 = true;
    String mid;
    if (!parseQuotedField(resp, "cover_mid", mid) && !parseNumericField(resp, "cover_mid", mid)) continue;
    uint32_t sn = 0;
    if (!autoconfig::validLoggerSn(std::string(mid.c_str()), sn)) continue;
    out.ip = ip;
    out.sn = sn;
    String wsn;
    out.inverterSerial = parseQuotedField(resp, "webdata_sn", wsn) ? wsn
                       : (parseNumericField(resp, "webdata_sn", wsn) ? wsn : String(""));
    String mac;
    out.mac = parseQuotedField(resp, "cover_sta_mac", mac) ? mac : String("");
    String ver;
    out.version = parseQuotedField(resp, "cover_ver", ver) ? ver : String("");
    Serial.printf("AutoConfig: http identity ip=%s sn=%u inverter_serial=%s\n", ip.c_str(), (unsigned)sn, out.inverterSerial.c_str());
    return true;
  }
  out.error = (overBudget() && !saw200) ? "http_timeout" : (saw401 ? "http_401" : (saw200 ? "bad_sn" : "http_unavailable"));
  return false;
}

static bool parseUdpReply(const String& resp, Result& r, String& why) {
  const int c1 = resp.indexOf(',');
  const int c2 = (c1 > 0) ? resp.indexOf(',', c1 + 1) : -1;
  if (c1 <= 0 || c2 <= c1) { why = "bad_format"; return false; }
  const String ipStr = resp.substring(0, c1);
  const String macStr = resp.substring(c1 + 1, c2);
  String snStr = resp.substring(c2 + 1);
  snStr.trim();
  IPAddress ip;
  if (!ip.fromString(ipStr)) { why = "bad_ip"; return false; }
  if (macStr.length() != 12) { why = "bad_mac"; return false; }
  for (size_t i = 0; i < macStr.length(); i++) {
    const char ch = macStr[i];
    const bool hex = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
    if (!hex) { why = "bad_mac"; return false; }
  }
  if (snStr.isEmpty() || snStr.length() > 10) { why = "bad_sn"; return false; }
  for (size_t i = 0; i < snStr.length(); i++) if (snStr[i] < '0' || snStr[i] > '9') { why = "bad_sn"; return false; }
  const uint64_t v = strtoull(snStr.c_str(), nullptr, 10);
  if (v > 0xFFFFFFFFULL) { why = "bad_sn"; return false; }
  r.found = true;
  r.source = "udp48899";
  r.ip = ip.toString();
  r.mac = macStr;
  r.sn = static_cast<uint32_t>(v);
  return true;
}

std::vector<Result> discoverUdp(uint16_t timeoutMs, const String& savedIp, UdpStats* stats) {
  std::vector<Result> out;
  UdpStats localStats;
  UdpStats& st = stats ? *stats : localStats;
  WiFiUDP udp;
  if (!udp.begin(48899)) { st.lastReject = "udp_bind_failed"; return out; }
  IPAddress broadcast = WiFi.localIP();
  const IPAddress mask = WiFi.subnetMask();
  for (int i = 0; i < 4; i++) broadcast[i] = static_cast<uint8_t>(broadcast[i] | static_cast<uint8_t>(~mask[i]));
  IPAddress savedAddr;
  const bool haveSaved = savedIp.length() > 0 && savedAddr.fromString(savedIp);
  const char* msg = "WIFIKIT-214028-READ";
  const uint32_t start = millis();
  for (int k = 0; k < 3; k++) {
    udp.beginPacket(broadcast, 48899);
    udp.write(reinterpret_cast<const uint8_t*>(msg), strlen(msg));
    udp.endPacket();
    st.sent++;
    if (haveSaved) {
      udp.beginPacket(savedAddr, 48899);
      udp.write(reinterpret_cast<const uint8_t*>(msg), strlen(msg));
      udp.endPacket();
      st.sent++;
    }
    if (k < 2) delay(300);
  }
  char buf[160];
  while (millis() - start < timeoutMs) {
    const int len = udp.parsePacket();
    if (len > 0) {
      const int n = udp.read(buf, sizeof(buf) - 1);
      if (n > 0) {
        buf[n] = '\0';
        String resp = String(buf);
        int cut = static_cast<int>(resp.length());
        for (size_t i = 0; i < resp.length(); i++) {
          if (resp[i] == '\r' || resp[i] == '\n') { cut = static_cast<int>(i); break; }
        }
        resp = resp.substring(0, cut);
        if (resp.startsWith("WIFIKIT-214028-READ")) continue;  // own echo
        st.received++;
        Result r;
        String why;
        if (!parseUdpReply(resp, r, why)) { st.rejected++; st.lastReject = why; continue; }
        bool dup = false;
        for (const Result& e : out) if (!r.mac.isEmpty() && e.mac == r.mac) dup = true;
        if (!dup) out.push_back(r);
      }
    }
    delay(10);
  }
  udp.stop();
  return out;
}


} // namespace LoggerDiscovery
