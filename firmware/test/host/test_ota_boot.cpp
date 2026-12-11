// Host tests for OTA first-boot confirmation policy.

#include <stdio.h>
#include "../../include/OtaBootPolicy.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main() {
  CHECK(!ota::shouldConfirmBoot(false, true, true, 60000));
  CHECK(!ota::shouldConfirmBoot(true, false, true, 60000));
  CHECK(!ota::shouldConfirmBoot(true, true, false, 60000));
  CHECK(!ota::shouldConfirmBoot(true, true, true, ota::kBootValidationGraceMs - 1));
  CHECK(ota::shouldConfirmBoot(true, true, true, ota::kBootValidationGraceMs));
  CHECK(ota::shouldConfirmBoot(true, true, true, ota::kBootValidationGraceMs + 1000));

  if (failures == 0) {
    printf("test_ota_boot: all checks passed\n");
    return 0;
  }
  printf("test_ota_boot: %d check(s) failed\n", failures);
  return 1;
}
