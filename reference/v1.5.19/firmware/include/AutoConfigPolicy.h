#pragma once
#include <stdint.h>

namespace autoconfig {

enum class State { idle, scanning, verifying, configured, need_sn, not_found, failed };

inline const char* stateName(State s) {
  switch(s) {
    case State::idle:return "idle";
    case State::scanning:return "scanning";
    case State::verifying:return "verifying";
    case State::configured:return "configured";
    case State::need_sn:return "need_sn";
    case State::not_found:return "not_found";
    default:return "failed";
  }
}

class AutoConfigPolicy {
 public:
  static constexpr uint32_t MIN_SCAN_INTERVAL_MS=600000;
  static uint32_t retryDelay(uint8_t i) { return i==0?60000u:(i==1?120000u:(i==2?300000u:600000u)); }

  bool inverterAuto=true;
  State state=State::idle;
  uint32_t ipChanges=0;
  uint8_t consecutiveFailures=0;

  bool canStart(uint32_t now, bool wifi, bool ota, bool manual,
                bool ipEmpty, uint32_t loggerSn, bool running=false) const {
    if(!wifi || ota || running || state==State::scanning || state==State::verifying) return false;
    (void)manual; // inverter_auto controls IP application, not whether a scan may run.
    if(!manual && hasScan_ && elapsed(now,lastScan_)<MIN_SCAN_INTERVAL_MS) return false;  // manual search always allowed
    if(state==State::not_found && !manual && now<retryAt_) return false;
    if(!manual && !ipEmpty && consecutiveFailures<3) return false;
    (void)loggerSn; // Empty SN is allowed to scan; it only blocks verification/application.
    return true;
  }

  bool start(uint32_t now, bool wifi, bool ota, bool manual,
             bool ipEmpty, uint32_t loggerSn, bool running=false) {
    if(!canStart(now,wifi,ota,manual,ipEmpty,loggerSn,running)) return false;
    state=State::scanning; lastScan_=now; hasScan_=true;
    return true;
  }

  void candidatesFound(uint32_t count, uint32_t loggerSn) {
    if(count==0) { markNotFound(lastScan_); return; }
    (void)loggerSn; state=State::verifying;  // SN may be learned during verification
  }

  void configured(bool changed) {
    state=State::configured; consecutiveFailures=0; retryIndex_=0; retryAt_=0;
    if(changed) ++ipChanges;
  }

  void failed() { state=State::failed; }
  bool mayChangeIp(bool manual) const { return inverterAuto || manual; }
  void verifiedButUnchanged() { state=State::idle; }

  void markNotFound(uint32_t now) {
    state=State::not_found;
    const uint8_t i=retryIndex_>3?3:retryIndex_;
    retryAt_=now+retryDelay(i);
    if(retryIndex_<3) ++retryIndex_;
  }

  bool noteConnectionResult(bool success) {
    if(success) { consecutiveFailures=0; return false; }
    if(consecutiveFailures<255) ++consecutiveFailures;
    return consecutiveFailures>=3;
  }

  uint32_t retryAt() const { return retryAt_; }
  uint32_t lastScan() const { return lastScan_; }
  bool hasScanned() const { return hasScan_; }

 private:
  uint32_t lastScan_=0;
  uint32_t retryAt_=0;
  uint8_t retryIndex_=0;
  bool hasScan_=false;
  static uint32_t elapsed(uint32_t now,uint32_t then) { return now-then; }
};

} // namespace autoconfig
