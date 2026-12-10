#pragma once
#include <stdint.h>
#include <string>
#include <vector>
namespace autoconfig {
struct CandidateCheck { std::string ip; uint32_t loggerSn=0; bool tcpOpen=false; bool v5FrameValid=false; bool modbusCrcValid=false; std::string inverterSerial; };
inline bool validLoggerCandidate(const CandidateCheck& c,uint32_t expectedLoggerSn) { return expectedLoggerSn!=0 && c.tcpOpen && c.v5FrameValid && c.modbusCrcValid && c.loggerSn==expectedLoggerSn; }
inline std::vector<CandidateCheck> selectVerifiedCandidates(const std::vector<CandidateCheck>& all,uint32_t expectedLoggerSn) { std::vector<CandidateCheck> out; if(expectedLoggerSn==0)return out; for(const auto& c:all)if(validLoggerCandidate(c,expectedLoggerSn))out.push_back(c); return out; }
inline std::string inverterSerialFromRegisters(const uint16_t regs[8]) { std::string out; out.reserve(10); for(int i=3;i<=7;i++){ const char hi=char((regs[i]>>8)&0xff),lo=char(regs[i]&0xff); if(hi>='0'&&hi<='9')out.push_back(hi); else if(hi!='\0'&&hi!=' ')return {}; if(lo>='0'&&lo<='9')out.push_back(lo); else if(lo!='\0'&&lo!=' ')return {}; } return out.size()==10?out:std::string(); }
} // namespace autoconfig
