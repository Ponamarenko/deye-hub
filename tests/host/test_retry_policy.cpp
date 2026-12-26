#include "retry_policy.h"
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

static void test_timeout_cooldown() {
  RetryPolicy p;
  CHECK(!p.cooldown_active(0));
  CHECK(p.attempts() == 0);

  // First timeout: cooldown starts, 1 attempt used, retry allowed.
  CHECK(p.note_timeout(1000));
  CHECK(p.attempts() == 1);
  CHECK(p.cooldown_active(1000));
  CHECK(p.cooldown_active(1999));
  CHECK(!p.cooldown_active(2000));

  // Second timeout while exhausted: no retry.
  CHECK(!p.note_timeout(2000));
  CHECK(p.attempts() == 1);

  // After cooldown, policy allows new block attempts but block is exhausted.
  CHECK(p.exhausted());
}

static void test_success_resets() {
  RetryPolicy p;
  p.note_timeout(1000);
  CHECK(p.attempts() == 1);
  p.note_success();
  CHECK(p.attempts() == 0);
  CHECK(!p.cooldown_active(5000));
}

static void test_reset_block() {
  RetryPolicy p;
  p.note_timeout(1000);
  p.note_timeout(2000);  // ignored, exhausted
  p.reset_block();
  CHECK(p.attempts() == 0);
  CHECK(!p.exhausted());
  CHECK(!p.cooldown_active(5000));
}

int main() {
  test_timeout_cooldown();
  test_success_resets();
  test_reset_block();

  if (failures == 0) {
    printf("test_retry_policy: all checks passed\n");
    return 0;
  }
  printf("test_retry_policy: %d failure(s)\n", failures);
  return 1;
}
