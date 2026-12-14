#include <cassert>
#include <cstdint>
#include <iostream>
#include "../../include/LoggerIdentity.h"
#include "v2/Stage2Policy.h"

int main() {
  // 1) Writes blocked for every flag/profile combination (stage 2).
  for (int ro = 0; ro < 2; ro++)
    for (int lock = 0; lock < 2; lock++)
      for (int conf = 0; conf < 2; conf++)
        assert(stage2::inverterWritesBlocked(ro != 0, lock != 0, conf != 0));

  // 2) Link state derivation: no cache -> NoData, fresh+ok -> Live,
  //    stale age -> Stale, disconnected with cache -> Lost.
  assert(stage2::deriveLinkState(true, false, 0, 5000) == stage2::LinkState::NoData);
  assert(stage2::deriveLinkState(false, false, 0, 5000) == stage2::LinkState::NoData);
  assert(stage2::deriveLinkState(true, true, 1000, 5000) == stage2::LinkState::Live);
  assert(stage2::deriveLinkState(true, true, 20000, 5000) == stage2::LinkState::Stale);
  assert(stage2::deriveLinkState(false, true, 1000, 5000) == stage2::LinkState::Lost);

  // 3) Telemetry presence defaults to nothing usable (absent != zero).
  stage2::TelemetryPresence pres;
  assert(!pres.any());
  pres.pv = true;
  assert(pres.pv && !pres.batt && !pres.soc && !pres.grid && !pres.load);

  // 4) Unverified logger candidates are rejected (wrong SN / bad CRC / SN=0).
  autoconfig::CandidateCheck good;
  good.ip = "192.168.25.14"; good.loggerSn = 3576343262u;
  good.tcpOpen = true; good.v5FrameValid = true; good.modbusCrcValid = true;
  good.inverterSerial = "2507245705";
  assert(autoconfig::validLoggerCandidate(good, 3576343262u));
  assert(!autoconfig::validLoggerCandidate(good, 0));
  assert(!autoconfig::validLoggerCandidate(good, 1111111111u));
  autoconfig::CandidateCheck badCrc = good;
  badCrc.modbusCrcValid = false;
  assert(!autoconfig::validLoggerCandidate(badCrc, 3576343262u));
  autoconfig::CandidateCheck noSn = good;
  noSn.loggerSn = 0;
  assert(!autoconfig::validLoggerCandidate(noSn, 3576343262u));

  // 5) Inverter serial extraction: valid ASCII digits only.
  uint16_t regs[8] = {0, 0, 0, 0x3235, 0x3037, 0x3234, 0x3537, 0x3035};
  assert(autoconfig::inverterSerialFromRegisters(regs) == "2507245705");
  uint16_t garbage[8] = {0};
  assert(autoconfig::inverterSerialFromRegisters(garbage).empty());

  std::cout << "stage2 policy: write block, link states, presence defaults, "
               "candidate rejection, serial extraction PASS\n";
  return 0;
}
