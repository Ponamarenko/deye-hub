// Gate for the automatic logger rescan.
#include "../../include/RescanPolicy.h"
#include <cassert>
#include <iostream>

int main() {
  using autoconfig::rescanAllowed;
  assert(rescanAllowed(true, -60, 1000, 0));                       // first time, good signal
  assert(!rescanAllowed(false, -60, 1000, 0));                     // Wi-Fi down
  assert(!rescanAllowed(true, -94, 1000, 0));                      // the owner's -94 dBm
  assert(!rescanAllowed(true, -86, 1000, 0));
  assert(rescanAllowed(true, -85, 1000, 0));
  assert(!rescanAllowed(true, -60, 500000, 100000));               // 6.7 min since last: wait
  assert(rescanAllowed(true, -60, 1000000, 100000));               // 15 min passed
  assert(!rescanAllowed(true, -60, 100000UL, 4294900000UL));       // millis() wrap: ~2 min elapsed
  assert(rescanAllowed(true, -60, 900000UL, 4294900000UL));        // millis() wrap: > 15 min elapsed
  std::cout << "rescan policy: weak signal, cooldown, millis() wrap PASS\n";
  return 0;
}