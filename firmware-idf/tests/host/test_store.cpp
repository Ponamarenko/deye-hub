#include "store.h"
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

static void test_ringbuffer_basic() {
  RingBuffer<5> rb;
  CHECK(rb.size() == 0);
  CHECK(!rb.full());

  rb.add(100, 1234, 1000);
  CHECK(rb.size() == 1);

  uint16_t val;
  ClockMs ts;
  CHECK(rb.get_latest(100, &val, &ts));
  CHECK(val == 1234);
  CHECK(ts == 1000);
}

static void test_ringbuffer_multiple() {
  RingBuffer<3> rb;
  rb.add(100, 1000, 1000);
  rb.add(200, 2000, 2000);
  rb.add(300, 3000, 3000);
  CHECK(rb.size() == 3);
  CHECK(rb.full());

  uint16_t val;
  ClockMs ts;
  CHECK(rb.get_latest(100, &val, &ts));
  CHECK(val == 1000);
  CHECK(rb.get_latest(200, &val, &ts));
  CHECK(val == 2000);
  CHECK(rb.get_latest(300, &val, &ts));
  CHECK(val == 3000);
}

static void test_ringbuffer_wraparound() {
  RingBuffer<3> rb;
  rb.add(100, 1000, 1000);
  rb.add(200, 2000, 2000);
  rb.add(300, 3000, 3000);
  CHECK(rb.full());

  // Add one more - should overwrite oldest
  rb.add(400, 4000, 4000);
  CHECK(rb.size() == 3);

  // 100 should be gone, 400 should be latest
  uint16_t val;
  ClockMs ts;
  CHECK(!rb.get_latest(100, &val, &ts));
  CHECK(rb.get_latest(200, &val, &ts));
  CHECK(val == 2000);
  CHECK(rb.get_latest(300, &val, &ts));
  CHECK(val == 3000);
  CHECK(rb.get_latest(400, &val, &ts));
  CHECK(val == 4000);
}

static void test_ringbuffer_get_all() {
  RingBuffer<5> rb;
  rb.add(100, 1000, 1000);
  rb.add(200, 2000, 2000);
  rb.add(100, 3000, 3000);
  rb.add(300, 4000, 4000);
  rb.add(100, 5000, 5000);

  uint16_t values[5];
  ClockMs timestamps[5];
  size_t count = rb.get_all(100, values, timestamps, 5);
  CHECK(count == 3);
  CHECK(values[0] == 5000);
  CHECK(values[1] == 3000);
  CHECK(values[2] == 1000);
}

int main() {
  test_ringbuffer_basic();
  test_ringbuffer_multiple();
  test_ringbuffer_wraparound();
  test_ringbuffer_get_all();

  if (failures == 0) {
    printf("test_store: all checks passed\n");
    return 0;
  }
  printf("test_store: %d failure(s)\n", failures);
  return 1;
}