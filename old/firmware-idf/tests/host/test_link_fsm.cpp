#include "link_fsm.h"
#include <cstdio>
#include <cstring>

using namespace deye;

static int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);              \
      failures++;                                                         \
    }                                                                     \
  } while (0)

static void test_connect_flow() {
  LinkFsm fsm;
  CHECK(fsm.state() == LinkState::kDisconnected);

  auto t = fsm.on_event(LinkEvent::kConnectRequested, 100);
  CHECK(t.from == LinkState::kDisconnected);
  CHECK(t.to == LinkState::kConnecting);
  CHECK(fsm.state() == LinkState::kConnecting);
  CHECK(!fsm.can_request());

  t = fsm.on_event(LinkEvent::kConnected, 200);
  CHECK(t.to == LinkState::kQuiet);
  CHECK(fsm.state() == LinkState::kQuiet);

  t = fsm.on_event(LinkEvent::kQuietDone, 500);
  CHECK(t.to == LinkState::kOnline);
  CHECK(fsm.state() == LinkState::kOnline);
  CHECK(fsm.can_request());
}

static void test_timeout_goes_to_cooldown() {
  LinkFsm fsm;
  fsm.on_event(LinkEvent::kConnectRequested, 100);
  fsm.on_event(LinkEvent::kConnected, 200);
  fsm.on_event(LinkEvent::kQuietDone, 500);
  CHECK(fsm.state() == LinkState::kOnline);

  auto t = fsm.on_event(LinkEvent::kRequestTimeout, 1000);
  CHECK(t.to == LinkState::kCooldown);
  CHECK(fsm.state() == LinkState::kCooldown);
  CHECK(!fsm.can_request());
}

static void test_stale_goes_to_degraded() {
  LinkFsm fsm;
  fsm.on_event(LinkEvent::kConnectRequested, 100);
  fsm.on_event(LinkEvent::kConnected, 200);
  fsm.on_event(LinkEvent::kQuietDone, 500);

  auto t = fsm.on_event(LinkEvent::kRequestStale, 1000);
  CHECK(t.to == LinkState::kDegraded);
  CHECK(fsm.state() == LinkState::kDegraded);
}

static void test_degraded_recovers_on_ok() {
  LinkFsm fsm;
  fsm.on_event(LinkEvent::kConnectRequested, 100);
  fsm.on_event(LinkEvent::kConnected, 200);
  fsm.on_event(LinkEvent::kQuietDone, 500);
  fsm.on_event(LinkEvent::kRequestStale, 1000);
  CHECK(fsm.state() == LinkState::kDegraded);

  auto t = fsm.on_event(LinkEvent::kRequestOk, 2000);
  CHECK(t.to == LinkState::kOnline);
  CHECK(fsm.state() == LinkState::kOnline);
}

static void test_close_from_any_state() {
  LinkFsm fsm;
  fsm.on_event(LinkEvent::kConnectRequested, 100);
  fsm.on_event(LinkEvent::kConnected, 200);

  auto t = fsm.on_event(LinkEvent::kCloseRequested, 300);
  CHECK(t.to == LinkState::kDisconnected);
  CHECK(fsm.state() == LinkState::kDisconnected);
}

static void test_reconnect_flow() {
  LinkFsm fsm;
  fsm.on_event(LinkEvent::kConnectRequested, 100);
  fsm.on_event(LinkEvent::kConnected, 200);
  fsm.on_event(LinkEvent::kQuietDone, 500);
  fsm.on_event(LinkEvent::kRequestTimeout, 1000);
  CHECK(fsm.state() == LinkState::kCooldown);

  auto t = fsm.on_event(LinkEvent::kConnectRequested, 3000);
  CHECK(t.to == LinkState::kReconnect);
  CHECK(fsm.state() == LinkState::kReconnect);

  t = fsm.on_event(LinkEvent::kConnected, 4000);
  CHECK(t.to == LinkState::kQuiet);
  CHECK(fsm.state() == LinkState::kQuiet);

  t = fsm.on_event(LinkEvent::kQuietDone, 4300);
  CHECK(t.to == LinkState::kOnline);
  CHECK(fsm.state() == LinkState::kOnline);
  CHECK(fsm.can_request());
}

int main() {
  test_connect_flow();
  test_timeout_goes_to_cooldown();
  test_stale_goes_to_degraded();
  test_degraded_recovers_on_ok();
  test_close_from_any_state();
  test_reconnect_flow();

  if (failures == 0) {
    printf("test_link_fsm: all checks passed\n");
    return 0;
  }
  printf("test_link_fsm: %d failure(s)\n", failures);
  return 1;
}