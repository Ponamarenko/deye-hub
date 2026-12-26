// Host tests for power/current scale detection (no Arduino).

#include <stdio.h>
#include <string.h>

#include "scale/ScaleDetector.h"

static int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);              \
      failures++;                                                         \
    }                                                                     \
  } while (0)

static scale::CycleInput factsCycle() {
  scale::CycleInput c;
  c.allBlocks = true;
  c.inverterW = 410;
  c.gridRaw = 2;
  c.loadRaw = 43;
  c.batteryW = 39;
  c.batteryV = 53.34f;
  c.batteryRawA = 7; // 0.07 A at 0.01 A/LSB
  return c;
}

static void testEval() {
  scale::CycleInput c = factsCycle();
  CHECK(scale::evalPower(c) == scale::DEC_COARSE);
  CHECK(scale::evalCurrent(c) == scale::DEC_COARSE);

  // Partial cycle -> unknown.
  scale::CycleInput p = c;
  p.allBlocks = false;
  CHECK(scale::evalPower(p) == scale::DEC_UNKNOWN);
  CHECK(scale::evalCurrent(p) == scale::DEC_UNKNOWN);

  // Zero/low inverter -> unknown.
  scale::CycleInput z = c;
  z.inverterW = 50;
  CHECK(scale::evalPower(z) == scale::DEC_UNKNOWN);

  // Fine-scale balance: grid+inv~=load at x1.
  scale::CycleInput f = c;
  f.inverterW = 410;
  f.gridRaw = 20;
  f.loadRaw = 430;
  CHECK(scale::evalPower(f) == scale::DEC_FINE);
}

static void testHysteresis() {
  scale::ScaleDetector d;
  scale::CycleInput c = factsCycle();
  d.ingest(c);
  d.ingest(c);
  // Two coarse cycles: not yet committed.
  CHECK(d.power == 1);
  CHECK(d.hasCommitted == false);
  d.ingest(c);
  // Third commits to coarse.
  CHECK(d.power == 10);
  CHECK(d.current == 10);
  CHECK(d.hasCommitted == true);
}

static void testOneSpikeDoesNotSwitch() {
  scale::ScaleDetector d;
  // Start committed to fine via 3 fine cycles.
  scale::CycleInput fine;
  fine.allBlocks = true;
  fine.inverterW = 410;
  fine.gridRaw = 20;
  fine.loadRaw = 430;
  fine.batteryW = 39;
  fine.batteryV = 53.34f;
  fine.batteryRawA = 70; // 0.70 A at 0.01 -> fine ratio ~1
  // Make current fine: rawA=70 -> measured 0.70, implied 0.731, ratio ~0.96 -> fine.
  d.ingest(fine); d.ingest(fine); d.ingest(fine);
  CHECK(d.power == 1);
  CHECK(d.current == 1);

  // One coarse spike must not switch.
  scale::CycleInput spike = factsCycle();
  d.ingest(spike);
  CHECK(d.power == 1);
  CHECK(d.current == 1);
}

static void testZeroPowerNoSwitch() {
  scale::ScaleDetector d;
  scale::CycleInput z;
  z.allBlocks = true;
  z.inverterW = 0;
  z.gridRaw = 0;
  z.loadRaw = 0;
  z.batteryW = 0;
  z.batteryV = 53.34f;
  z.batteryRawA = 0;
  for (int i = 0; i < 5; i++) d.ingest(z);
  CHECK(d.power == 1);
  CHECK(d.hasCommitted == false);
}

static void testPartialCycleNoSwitch() {
  scale::ScaleDetector d;
  scale::CycleInput c = factsCycle();
  c.allBlocks = false;
  for (int i = 0; i < 5; i++) d.ingest(c);
  CHECK(d.power == 1);
  CHECK(d.hasCommitted == false);
}

static void testManualOverride() {
  scale::ScaleDetector d;
  // Even with coarse facts, manual 1 forces fine.
  d.setManual(1);
  CHECK(d.power == 1);
  CHECK(strcmp(d.confidence(), "manual") == 0);
  scale::CycleInput c = factsCycle();
  for (int i = 0; i < 5; i++) d.ingest(c);
  CHECK(d.power == 1);

  scale::ScaleDetector d2;
  d2.setManual(10);
  CHECK(d2.power == 10);
  for (int i = 0; i < 5; i++) d2.ingest(c);
  CHECK(d2.power == 10);
}

static void testLoadedStored() {
  scale::ScaleDetector d;
  d.loadStored(10, 10);
  CHECK(d.power == 10);
  CHECK(d.current == 10);
  CHECK(d.hasCommitted == true);
  CHECK(strcmp(d.confidence(), "high") == 0);
}

static void testResetStreaks() {
  scale::ScaleDetector d;
  scale::CycleInput c = factsCycle();
  d.ingest(c);
  d.ingest(c);
  CHECK(d.powerCoarseStreak == 2);
  d.resetStreaks();
  CHECK(d.powerCoarseStreak == 0);
}

int main() {
  testEval();
  testHysteresis();
  testOneSpikeDoesNotSwitch();
  testZeroPowerNoSwitch();
  testPartialCycleNoSwitch();
  testManualOverride();
  testLoadedStored();
  testResetStreaks();

  if (failures == 0) {
    printf("test_scale: all checks passed\n");
    return 0;
  }
  printf("test_scale: %d failure(s)\n", failures);
  return 1;
}
