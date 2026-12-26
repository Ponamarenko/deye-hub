#include "../firmware/include/AutoConfigPolicy.h"
#include "../firmware/include/SubnetScanPlan.h"
#include "../firmware/include/LoggerIdentity.h"
#include "../firmware/include/LoggerDiscoveryPolicy.h"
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
  assert(migrateKnownLoggerSerial("192.168.25.14",3576343269u)==3576343262u);
  assert(migrateKnownLoggerSerial("192.168.25.14",3576343262u)==3576343262u);
  assert(migrateKnownLoggerSerial("192.168.25.15",3576343269u)==3576343269u);
  uint16_t regs[8]={0,0,0,0x3235,0x3037,0x3234,0x3537,0x3035};
  assert(inverterSerialFromRegisters(regs)=="2507245705");
  std::cout<<"candidates: zero, one, two; wrong logger SN and CRC ignored; inverter ASCII serial PASS\n";
}
static void policyTests(){
  AutoConfigPolicy p;
  assert(p.start(1000,true,false,false,true,3576343262u));
  p.candidatesFound(2,0); assert(p.state==State::verifying);  // v1.4.48: SN may be learned during verification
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
  assert(!disabled.start(600001,true,true,true,true,123));
  assert(!disabled.start(600001,false,false,true,true,123));
  std::cout<<"policy: 3 failures, verifying (SN learned later), retry 1/2/5/10 min, auto=false, cooldown, Wi-Fi/OTA guards PASS\n";
}

static void adaptiveDiscoveryTests(){
  assert(validTcpStatus("ok") && validTcpStatus("refused") && validTcpStatus("timeout"));
  assert(!validTcpStatus("bad_sn"));
  assert(validV5Status("ok") && validV5Status("timeout") && validV5Status("bad_frame") &&
         validV5Status("bad_sn") && validV5Status("bad_crc") && validV5Status("not_tried"));
  assert(!validV5Status("refused"));
  assert(validDiscoveryResult("found") && validDiscoveryResult("not_found") &&
         validDiscoveryResult("need_sn") && validDiscoveryResult("cancelled"));
  assert(!validDiscoveryResult("scanning"));
  assert(resourceSocketError(ENFILE) && resourceSocketError(EMFILE) &&
         resourceSocketError(ENOMEM) && resourceSocketError(ENOBUFS));
  assert(!resourceSocketError(EINVAL));
  assert(initialScanBatch()==4);
  assert(nextScanBatchAfterPressure(4)==2);
  assert(nextScanBatchAfterPressure(2)==1);
  assert(nextScanBatchAfterPressure(1)==1);
  assert(nextScanBatchAfterClean(4,19)==4);
  assert(nextScanBatchAfterClean(4,20)==5);
  assert(nextScanBatchAfterClean(5,20)==6);
  assert(nextScanBatchAfterClean(6,20)==6);
  assert(nextScanBatchAfterClean(4,20,8)==3);
  assert(scanBudgetMs(252,4,400)==33350);
  assert(scanBudgetMs(24,4,400)==7700);
  assert(scanBudgetMs(254,6,400)==24350);
  assert(scanBudgetMs(252,1,400)==60000);
  uint32_t sn=0;
  assert(validLoggerSn("3576343262",sn)&&sn==3576343262u);
  assert(!validLoggerSn("",sn)); assert(!validLoggerSn("0",sn));
  assert(!validLoggerSn("12x",sn)); assert(!validLoggerSn("-1",sn));
  assert(!validLoggerSn("4294967296",sn));
  auto plan=makeSubnetPlan("192.168.25.136","255.255.255.0","192.168.25.1");
  auto ordered=orderScanHosts(plan,"192.168.25.14");
  assert(ordered.size()==plan.hosts.size());
  assert(ordered[0]==0xC0A8190Eu);
  assert(ordered[1]==0xC0A8190Bu);
  assert(ordered[6]==0xC0A81911u);
  assert(std::find(ordered.begin(),ordered.end(),0xC0A81901u)==ordered.end());
  auto noSaved=orderScanHosts(plan,"");
  assert(noSaved.front()==plan.hosts.front());
  std::cout<<"adaptive discovery: batch 4..6, resource backoff, 20-clean growth, sdkconfig ceiling, dynamic timeout, logger SN validation, saved-IP ordering PASS\n";
}

int main(){subnetTests();candidateTests();policyTests();adaptiveDiscoveryTests();std::cout<<"ALL AUTOCONFIG TESTS PASSED\n";}
