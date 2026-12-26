#include "budget.h"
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

static void test_budget_initial() {
  Budget b;
  CHECK(b.level() == 100);
  CHECK(b.can_afford(50));
  CHECK(!b.can_afford(150));
}

static void test_budget_spend() {
  Budget b;
  CHECK(b.spend(30));
  CHECK(b.level() == 70);
  CHECK(b.spend(20));
  CHECK(b.level() == 50);
  CHECK(!b.spend(60));
  CHECK(b.level() == 50);
}

static void test_budget_refill() {
  Budget b;
  b.spend(90);
  CHECK(b.level() == 10);

  // Simulate 1 second passing
  b.refill(1000);
  CHECK(b.level() == 20);

  // Another second
  b.refill(2000);
  CHECK(b.level() == 30);

  // Fill to max
  for (int i = 0; i < 8; ++i) {
    b.refill(3000 + i * 1000);
  }
  CHECK(b.level() == 100);
}

static void test_budget_reset() {
  Budget b;
  b.spend(50);
  CHECK(b.level() == 50);
  b.reset();
  CHECK(b.level() == 100);
}

int main() {
  test_budget_initial();
  test_budget_spend();
  test_budget_refill();
  test_budget_reset();

  if (failures == 0) {
    printf("test_budget: all checks passed\n");
    return 0;
  }
  printf("test_budget: %d failure(s)\n", failures);
  return 1;
}