#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include <algorithm>
#include <errno.h>
#include "SubnetScanPlan.h"

namespace autoconfig {
inline bool resourceSocketError(int e) {
  return e==ENFILE || e==EMFILE || e==ENOMEM || e==ENOBUFS;
}
inline int initialScanBatch() { return 4; }
inline int nextScanBatchAfterPressure(int current) { return current>1 ? std::max(1,current/2) : 1; }
inline int nextScanBatchAfterClean(int current,int successfulAddresses,int sdkMaxSockets=0) {
  if(successfulAddresses<20) return current;
  int ceiling=6;
  if(sdkMaxSockets>0) ceiling=std::min(ceiling,std::max(1,sdkMaxSockets-5));
  return std::min(ceiling,current+1);
}
inline uint32_t scanBudgetMs(size_t addresses,int batch,uint32_t timeoutMs) {
  if(batch<1) batch=1;
  uint64_t calculated=((addresses+(size_t)batch-1)/(size_t)batch)*(uint64_t)(timeoutMs+50u)+5000u;
  return (uint32_t)std::min<uint64_t>(60000u,calculated);
}
inline bool validTcpStatus(const std::string& s) {
  return s=="ok" || s=="refused" || s=="timeout";
}
inline bool validV5Status(const std::string& s) {
  return s=="ok" || s=="timeout" || s=="bad_frame" || s=="bad_sn" ||
         s=="bad_crc" || s=="not_tried" || s=="raw502_ok";
}
inline bool validDiscoveryResult(const std::string& s) {
  return s=="found" || s=="not_found" || s=="need_sn" || s=="cancelled";
}
inline bool validLoggerSn(const std::string& s,uint32_t& out) {
  if(s.empty()) return false;
  uint64_t value=0;
  for(char c:s) { if(c<'0'||c>'9') return false; value=value*10u+(uint32_t)(c-'0'); if(value>4294967295ULL) return false; }
  if(value==0) return false;
  out=(uint32_t)value; return true;
}
inline std::vector<uint32_t> orderScanHosts(const SubnetPlan& plan,const std::string& savedIp) {
  std::vector<uint32_t> ordered;
  uint32_t saved=0;
  if(!savedIp.empty() && parseIPv4(savedIp,saved) && (saved&0xFFFFFF00u)==plan.network) {
    if(std::find(plan.hosts.begin(),plan.hosts.end(),saved)!=plan.hosts.end()) ordered.push_back(saved);
    for(int delta=-3;delta<=3;delta++) {
      if(delta==0) continue;
      int host=(int)(saved&255u)+delta;
      if(host<1||host>254) continue;
      uint32_t ip=plan.network|(uint32_t)host;
      if(std::find(plan.hosts.begin(),plan.hosts.end(),ip)!=plan.hosts.end() &&
         std::find(ordered.begin(),ordered.end(),ip)==ordered.end()) ordered.push_back(ip);
    }
  }
  for(uint32_t ip:plan.hosts)
    if(std::find(ordered.begin(),ordered.end(),ip)==ordered.end()) ordered.push_back(ip);
  return ordered;
}
} // namespace autoconfig
