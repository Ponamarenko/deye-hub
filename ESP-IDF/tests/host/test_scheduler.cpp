#include "scheduler.h"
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

static void test_scheduler_add_remove() {
  Scheduler s;
  CHECK(s.count() == 0);

  CHECK(s.add_request(100, Priority::kHigh, 1000));
  CHECK(s.count() == 1);

  CHECK(s.add_request(200, Priority::kNormal, 2000));
  CHECK(s.count() == 2);

  // Cannot add duplicate
  CHECK(!s.add_request(100, Priority::kLow, 3000));
  CHECK(s.count() == 2);

  s.remove_request(100);
  CHECK(s.count() == 1);
}

static void test_scheduler_get_next() {
  Scheduler s;
  s.add_request(100, Priority::kHigh, 1000);
  s.add_request(200, Priority::kNormal, 1000);

  // At time 0, nothing is due (first due at 1000ms)
  uint16_t addr;
  Priority prio;
  CHECK(!s.get_next_request(0, &addr, &prio));

  // At time 1000, both are due, high priority first
  CHECK(s.get_next_request(1000, &addr, &prio));
  CHECK(addr == 100);
  CHECK(prio == Priority::kHigh);

  // Complete it, next due at 2000
  s.complete_request(100, 1000);

  // At time 1500, only 200 is due
  CHECK(s.get_next_request(1500, &addr, &prio));
  CHECK(addr == 200);
  CHECK(prio == Priority::kNormal);
}

static void test_scheduler_priority_order() {
  Scheduler s;
  s.add_request(100, Priority::kLow, 1000);
  s.add_request(200, Priority::kHigh, 1000);
  s.add_request(300, Priority::kCritical, 1000);

  // At time 0, nothing is due
  uint16_t addr;
  Priority prio;
  CHECK(!s.get_next_request(0, &addr, &prio));

  // At time 1000, all are due, critical should come first
  CHECK(s.get_next_request(1000, &addr, &prio));
  CHECK(addr == 300);
  CHECK(prio == Priority::kCritical);

  // Complete it, next due at 2000
  s.complete_request(300, 1000);

  CHECK(s.get_next_request(1000, &addr, &prio));
  CHECK(addr == 200);
  CHECK(prio == Priority::kHigh);

  // Complete it, next due at 2000
  s.complete_request(200, 1000);

  CHECK(s.get_next_request(1000, &addr, &prio));
  CHECK(addr == 100);
  CHECK(prio == Priority::kLow);
}

static void test_scheduler_update_interval() {
  Scheduler s;
  s.add_request(100, Priority::kNormal, 1000);

  // At time 0, nothing is due
  uint16_t addr;
  Priority prio;
  CHECK(!s.get_next_request(0, &addr, &prio));

  // At time 1000, it's due
  CHECK(s.get_next_request(1000, &addr, &prio));

  // Update interval to 500ms
  s.update_interval(100, 500);

  // Complete it, next due at 1500 (1000 + 500)
  s.complete_request(100, 1000);

  // At time 1200, it should not be due yet
  CHECK(!s.get_next_request(1200, &addr, &prio));

  // At time 1500, it should be due
  CHECK(s.get_next_request(1500, &addr, &prio));
}

int main() {
  test_scheduler_add_remove();
  test_scheduler_get_next();
  test_scheduler_priority_order();
  test_scheduler_update_interval();

  if (failures == 0) {
    printf("test_scheduler: all checks passed\n");
    return 0;
  }
  printf("test_scheduler: %d failure(s)\n", failures);
  return 1;
}