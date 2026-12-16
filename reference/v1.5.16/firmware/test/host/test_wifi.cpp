// Host tests for the backup access point rules (no Arduino).

#include <stdio.h>

#include "wifi/FallbackApPolicy.h"

static int failures = 0;

#define CHECK(cond)                                             \
  do {                                                          \
    if (!(cond)) {                                              \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
      failures++;                                               \
    }                                                           \
  } while (0)

static void testNoApOnHealthyLink() {
  wifi::FallbackPolicy p;
  wifi::Settings s;
  p.configure(s);
  CHECK(p.decide(1000, true, false) == wifi::Action::None);
  CHECK(p.decide(1000, false, false) == wifi::Action::None);
}

static void testStartAfterFailureStreak() {
  wifi::FallbackPolicy p;
  p.configure(wifi::Settings());

  for (int i = 0; i < 4; i++) p.noteAttempt(false, 1000 + i * 1000);
  CHECK(p.decide(10000, false, false) == wifi::Action::None);

  p.noteAttempt(false, 6000);
  CHECK(p.failures() == 5);
  CHECK(p.decide(10000, false, false) == wifi::Action::Start);
}

static void testSuccessfulAttemptResetsStreak() {
  wifi::FallbackPolicy p;
  p.configure(wifi::Settings());
  for (int i = 0; i < 4; i++) p.noteAttempt(false, 1000);
  p.noteAttempt(true, 2000);
  CHECK(p.failures() == 0);
  CHECK(p.decide(10000, false, false) == wifi::Action::None);
}

static void testStartAfterDownTimeout() {
  wifi::FallbackPolicy p;
  p.configure(wifi::Settings());
  p.noteLinkLost(5000);
  CHECK(p.decide(5000 + 60000, false, false) == wifi::Action::None);
  CHECK(p.decide(5000 + 300000, false, false) == wifi::Action::Start);
}

static void testKeepApWhileDown() {
  wifi::FallbackPolicy p;
  p.configure(wifi::Settings());
  p.noteLinkLost(5000);
  CHECK(p.decide(5000 + 300000, false, true) == wifi::Action::None);
}

static void testStopAfterHold() {
  wifi::FallbackPolicy p;
  p.configure(wifi::Settings());
  p.noteLinkLost(1000);
  CHECK(p.decide(400000, false, false) == wifi::Action::Start);

  p.noteLinkUp(400000);
  CHECK(p.decide(400000 + 60000, true, true) == wifi::Action::None);
  CHECK(p.decide(400000 + 600000, true, true) == wifi::Action::Stop);
}

static void testDisabledStopsAp() {
  wifi::FallbackPolicy p;
  wifi::Settings s;
  s.enabled = false;
  p.configure(s);
  CHECK(p.decide(1000, false, true) == wifi::Action::Stop);
  CHECK(p.decide(1000, false, false) == wifi::Action::None);
}

static void testRecoveryWindow() {
  wifi::FallbackPolicy p;
  p.configure(wifi::Settings());
  p.noteLinkUp(1000);
  CHECK(p.decide(2000, true, false) == wifi::Action::None);

  p.requestRecovery(2000);
  CHECK(p.decide(3000, true, false) == wifi::Action::Start);
  CHECK(p.decide(3000, true, true) == wifi::Action::None);

  // After the hold the normal rules apply again and the AP closes.
  CHECK(p.decide(2000 + 600000, true, true) == wifi::Action::Stop);
}

static void testRecoveryWorksWithFeatureOff() {
  wifi::FallbackPolicy p;
  wifi::Settings s;
  s.enabled = false;
  p.configure(s);
  p.requestRecovery(1000);
  CHECK(p.decide(2000, true, false) == wifi::Action::Start);
  CHECK(p.decide(1000 + 600001, true, true) == wifi::Action::Stop);
}

int main() {
  testNoApOnHealthyLink();
  testStartAfterFailureStreak();
  testSuccessfulAttemptResetsStreak();
  testStartAfterDownTimeout();
  testKeepApWhileDown();
  testStopAfterHold();
  testDisabledStopsAp();
  testRecoveryWindow();
  testRecoveryWorksWithFeatureOff();

  if (failures == 0) {
    printf("test_wifi: all checks passed\n");
    return 0;
  }
  printf("test_wifi: %d check(s) failed\n", failures);
  return 1;
}
