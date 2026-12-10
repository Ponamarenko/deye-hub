#pragma once
#include <stdint.h>
#include <string>
#include <vector>

namespace autoconfig {

struct SubnetPlan {
  bool valid = false;
  std::string error;
  uint32_t network = 0;
  uint32_t broadcast = 0;
  std::vector<uint32_t> hosts;
};

inline bool parseIPv4(const std::string& text, uint32_t& out) {
  uint32_t parts[4] = {0,0,0,0};
  size_t start = 0;
  for (int i=0;i<4;i++) {
    size_t end = text.find('.', start);
    if (i == 3) end = std::string::npos;
    else if (end == std::string::npos) return false;
    const size_t stop = end == std::string::npos ? text.size() : end;
    if (stop == start || stop-start > 3) return false;
    uint32_t v=0;
    for(size_t p=start;p<stop;p++) {
      if(text[p]<'0'||text[p]>'9') return false;
      v=v*10u+uint32_t(text[p]-'0');
    }
    if(v>255) return false;
    parts[i]=v;
    start=stop+1;
  }
  if(start != text.size()+1) return false;
  out=(parts[0]<<24)|(parts[1]<<16)|(parts[2]<<8)|parts[3];
  return true;
}

inline std::string formatIPv4(uint32_t ip) {
  return std::to_string((ip>>24)&255)+"."+std::to_string((ip>>16)&255)+"."+
         std::to_string((ip>>8)&255)+"."+std::to_string(ip&255);
}

inline bool isPrivateRFC1918(uint32_t ip) {
  const uint8_t a=(ip>>24)&255, b=(ip>>16)&255;
  return a==10 || (a==172 && b>=16 && b<=31) || (a==192 && b==168);
}

// Always build exactly the /24 containing the station address. The supplied
// mask is validated as an IPv4 value but intentionally never widens the scan.
inline SubnetPlan makeSubnetPlan(const std::string& localText,
                                 const std::string& maskText,
                                 const std::string& gatewayText) {
  SubnetPlan p;
  uint32_t local=0, mask=0, gateway=0;
  if(!parseIPv4(localText,local) || !parseIPv4(maskText,mask) || local==0) {
    p.error="invalid local address or mask"; return p;
  }
  if(!isPrivateRFC1918(local)) { p.error="local address is outside RFC1918"; return p; }
  if(!gatewayText.empty() && !parseIPv4(gatewayText,gateway)) {
    p.error="invalid gateway"; return p;
  }
  p.network=local & 0xFFFFFF00u;
  p.broadcast=p.network | 0xFFu;
  for(uint32_t host=1;host<=254;host++) {
    const uint32_t ip=p.network|host;
    if(ip==local || (!gatewayText.empty() && ip==gateway) || ip==p.broadcast) continue;
    p.hosts.push_back(ip);
  }
  p.valid=true;
  return p;
}

} // namespace autoconfig
