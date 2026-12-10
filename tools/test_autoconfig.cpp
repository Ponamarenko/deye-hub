#include "../firmware/include/AutoConfigPolicy.h"
#include "../firmware/include/SubnetScanPlan.h"
#include "../firmware/include/LoggerIdentity.h"
#include <cassert>
#include <iostream>
#include <algorithm>

using namespace autoconfig;
static void subnetTests(){
  uint32_t ip=0; assert(parseIPv4("192.168.25.136",ip));
  auto a=makeSubnetPlan("192.168.25.136","255.255.255.0","192.168.25.1");
  assert(a.valid && a.hosts.size()==252);
  assert(a.network==0xC0A81900u && a.broadcast==0xC0A819FFu);
  assert(std::find(a.hosts.begin(),a.hosts.end(),0xC0A81988u)==a.hosts.end());
  assert(std::find(a.hosts.begin(),a.hosts.end(),0xC0A81901u)==a.hosts.end());
  assert(std::find(a.hosts.begin(),a.hosts.end(),0xC0A819FFu)==a.hosts.end());
  assert(a.hosts.front()==0xC0A81902u);
  auto b=makeSubnetPlan("192.168.25.136","255.255.0.0","192.168.25.1");
  assert(b.valid && b.network==a.network && b.hosts.size()==252);
  auto c=makeSubnetPlan("192.168.25.136","255.255.255.128","192.168.25.129");
  assert(c.valid && c.hosts.size()==252);
  assert(!makeSubnetPlan("8.8.8.8","255.255.255.0","8.8.8.1").valid);
  assert(!makeSubnetPlan("172.32.0.2","255.255.255.0","172.32.0.1").valid);
  std::cout<<"subnet: /24, wide mask, narrow mask, RFC1918 and exclusions PASS\n";
}
static void candidateTests(){
  CandidateCheck good{"192.168.25.14",3576343262u,true,true,true,"2507245705"};
  CandidateCheck wrongSn{"192.168.25.15",1234567890u,true,true,true,"1111111111"};
  CandidateCheck badCrc{"192.168.25.16",3576343262u,true,true,false,"2507245705"};
  CandidateCheck second{"192.168.25.17",3576343262u,true,true,true,"2507245705"};
  assert(selectVerifiedCandidates({},3576343262u).empty());
  assert(selectVerifiedCandidates({good},3576343262u).size()==1);
  assert(selectVerifiedCandidates({good,wrongSn,second},3576343262u).size()==2);
  assert(selectVerifiedCandidates({good},0).empty());
  assert(!validLoggerCandidate(wrongSn,3576343262u));
  assert(!validLoggerCandidate(badCrc,3576343262u));
  uint16_t regs[8]={0,0,0,0x3235,0x3037,0x3234,0x3537,0x3035};
  assert(inverterSerialFromRegisters(regs)=="2507245705");
  std::cout<<"candidates: zero, one, two; wrong logger SN and CRC ignored; inverter ASCII serial PASS\\n";
}
static void policyTests(){
  AutoConfigPolicy p;
  assert(p.start(1000,true,false,false,true,3576343262u));
  p.candidatesFound(2,0); assert(p.state==State::need_sn);
  AutoConfigPolicy f;
  assert(!f.noteConnectionResult(false));
  assert(!f.noteConnectionResult(false));
  assert(f.noteConnectionResult(false));
  assert(f.start(700000,true,false,false,false,3576343262u));
  f.candidatesFound(1,3576343262u); assert(f.state==State::verifying);
  f.configured(true); assert(f.ipChanges==1);
  AutoConfigPolicy retry;
  assert(retry.start(1,true,false,false,true,0));
  retry.markNotFound(1); assert(retry.retryAt()==60001);
  assert(!retry.start(60000,true,false,false,true,0));
  assert(retry.start(600001,true,false,false,true,0));
  retry.markNotFound(600001); assert(retry.retryAt()==720001);
  assert(retry.start(1200001,true,false,false,true,0));
  retry.markNotFound(1200001); assert(retry.retryAt()==1500001);
  assert(retry.start(1800001,true,false,false,true,0));
  retry.markNotFound(1800001); assert(retry.retryAt()==2400001);
  AutoConfigPolicy disabled; disabled.inverterAuto=false;
  assert(disabled.start(1,true,false,false,true,123));
  assert(!disabled.mayChangeIp(false)); assert(disabled.mayChangeIp(true));
  assert(!disabled.start(5000,true,false,true,true,123));
  assert(!disabled.start(5000,true,false,true,true,123));
  assert(!disabled.start(600001,true,true,true,true,123));
  assert(!disabled.start(600001,false,false,true,true,123));
  std::cout<<"policy: 3 failures, need_sn, retry 1/2/5/10 min, auto=false, cooldown, Wi-Fi/OTA guards PASS\n";
}
int main(){subnetTests();candidateTests();policyTests();std::cout<<"ALL AUTOCONFIG TESTS PASSED\n";}
