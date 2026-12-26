#include "store.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace deye;

static int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);              \
      failures++;                                                         \
    }                                                                     \
  } while (0)

static void test_store_basic() {
  Store store;
  
  // Test basic operations
  store.set_register(0x1000, 0x1234);
  store.set_register(0x1001, 0x5678);
  
  CHECK(store.get_register(0x1000) == 0x1234);
  CHECK(store.get_register(0x1001) == 0x5678);
  CHECK(store.get_register(0x1002) == 0);  // Non-existent register
  
  CHECK(store.size() == 2);
  CHECK(store.has_register(0x1000));
  CHECK(store.has_register(0x1001));
  CHECK(!store.has_register(0x1002));
}

static void test_store_add() {
  Store store;
  
  store.add(0x2000, 0x1111);
  store.add(0x2000, 0x2222);  // Update existing register
  
  CHECK(store.get_register(0x2000) == 0x2222);
  CHECK(store.size() == 1);
}

static void test_store_snapshot() {
  Store store;
  
  store.set_register(0x3000, 0xAABB);
  store.set_register(0x3001, 0xCCDD);
  
  auto snapshot = store.create_snapshot();
  CHECK(snapshot.size() == 2);
  CHECK(snapshot.at(0x3000).value == 0xAABB);
  CHECK(snapshot.at(0x3001).value == 0xCCDD);
}

static void test_store_clear() {
  Store store;
  
  store.set_register(0x4000, 0x1234);
  store.set_register(0x4001, 0x5678);
  
  CHECK(store.size() == 2);
  
  store.clear();
  CHECK(store.size() == 0);
  CHECK(!store.has_register(0x4000));
  CHECK(!store.has_register(0x4001));
}

static void test_store_data_structures() {
  Store store;
  
  // Test get_latest
  store.set_register(0x5000, 0x1111);
  deye::RegisterData data;
  CHECK(store.get_latest(0x5000, &data));
  CHECK(data.value == 0x1111);
  CHECK(!store.get_latest(0x5001, &data));  // Non-existent
  
  // Test get_all
  auto all_data = store.get_all(0x5000);
  CHECK(all_data.size() == 1);
  CHECK(all_data[0].value == 0x1111);
}

int main() {
  test_store_basic();
  test_store_add();
  test_store_snapshot();
  test_store_clear();
  test_store_data_structures();
  
  if (failures == 0) {
    printf("test_store: all checks passed\n");
    return 0;
  } else {
    printf("test_store: %d checks failed\n", failures);
    return 1;
  }
}