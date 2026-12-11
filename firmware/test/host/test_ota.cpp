// Host tests for OTA rules (no Arduino).

#include <stdio.h>
#include <string.h>

#include "ota/OtaPolicy.h"

static int failures = 0;

#define CHECK(cond)                                             \
  do {                                                          \
    if (!(cond)) {                                              \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
      failures++;                                               \
    }                                                           \
  } while (0)

static void testParse() {
  uint16_t v[4] = {0, 0, 0, 0};
  size_t parts = 0;
  CHECK(ota::parseVersion("1.3.1", v, &parts));
  CHECK(parts == 3 && v[0] == 1 && v[1] == 3 && v[2] == 1);
  CHECK(ota::parseVersion("v2.0", v, &parts));
  CHECK(parts == 2 && v[0] == 2 && v[1] == 0 && v[2] == 0);

  CHECK(!ota::parseVersion("", v, nullptr));
  CHECK(!ota::parseVersion("1..3", v, nullptr));
  CHECK(!ota::parseVersion("1.3.", v, nullptr));
  CHECK(!ota::parseVersion("1.3.1a", v, nullptr));
  CHECK(!ota::parseVersion("1.2.3.4.5", v, nullptr));
  CHECK(!ota::parseVersion("70000", v, nullptr));
}

static void testCompare() {
  CHECK(ota::compareVersions("1.3.1", "1.3.0") == 1);
  CHECK(ota::compareVersions("1.3.0", "1.3.1") == -1);
  CHECK(ota::compareVersions("1.3", "1.3.0") == 0);
  CHECK(ota::compareVersions("1.10.0", "1.9.9") == 1);
  CHECK(ota::compareVersions("2.0.0", "1.99.99") == 1);

  CHECK(ota::isNewer("1.3.1", "1.3.0"));
  CHECK(!ota::isNewer("1.3.0", "1.3.0"));
  CHECK(!ota::isNewer("1.2.9", "1.3.0"));
  CHECK(!ota::isNewer("garbage", "1.3.0"));
}

static ota::Manifest goodManifest() {
  ota::Manifest m = {};
  strcpy(m.version, "1.3.1");
  strcpy(m.url, "https://example.com/fw/firmware.bin");
  strcpy(m.sha256, "9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08");
  m.size = 1400000;
  return m;
}

static void testValidate() {
  ota::Manifest m = goodManifest();
  CHECK(ota::validateManifest(m, "1.3.0", 1900544) == ota::Reject::None);

  CHECK(ota::validateManifest(m, "1.3.1", 1900544) == ota::Reject::NotNewer);
  CHECK(ota::validateManifest(m, "1.4.0", 1900544) == ota::Reject::NotNewer);

  ota::Manifest bad = goodManifest();
  strcpy(bad.version, "1.x");
  CHECK(ota::validateManifest(bad, "1.3.0", 0) == ota::Reject::VersionInvalid);

  bad = goodManifest();
  strcpy(bad.url, "http://example.com/fw.bin");
  CHECK(ota::validateManifest(bad, "1.3.0", 0) == ota::Reject::UrlNotHttps);

  bad = goodManifest();
  strcpy(bad.sha256, "abc");
  CHECK(ota::validateManifest(bad, "1.3.0", 0) == ota::Reject::ShaInvalid);

  bad = goodManifest();
  bad.size = 0;
  CHECK(ota::validateManifest(bad, "1.3.0", 0) == ota::Reject::SizeZero);

  bad = goodManifest();
  bad.size = 2000000;
  CHECK(ota::validateManifest(bad, "1.3.0", 1900544) == ota::Reject::SizeTooBig);
  // Unknown slot size: the size must still be present, but is not compared.
  CHECK(ota::validateManifest(bad, "1.3.0", 0) == ota::Reject::None);
}

static void testUploadSize() {
  CHECK(ota::validateUploadSize(1535104, 1900544) == ota::UploadSizeReject::None);
  CHECK(ota::validateUploadSize(0, 1900544) == ota::UploadSizeReject::Empty);
  CHECK(ota::validateUploadSize(1535104, 0) == ota::UploadSizeReject::SlotUnknown);
  CHECK(ota::validateUploadSize(1900545, 1900544) == ota::UploadSizeReject::TooLarge);
}

static void testRetryPolicy() {
  ota::RetryPolicy r;
  CHECK(r.allowed("1.3.1", 1000));

  r.noteFailure("1.3.1", 1000);
  CHECK(r.attempts() == 1);
  // Cooldown 30 s after the first failure.
  CHECK(!r.allowed("1.3.1", 1000 + 29999));
  CHECK(r.allowed("1.3.1", 1000 + 30000));

  r.noteFailure("1.3.1", 31000);
  CHECK(r.attempts() == 2);
  CHECK(!r.allowed("1.3.1", 31000 + 60000));
  CHECK(r.allowed("1.3.1", 31000 + 120000));

  r.noteFailure("1.3.1", 200000);
  CHECK(r.attempts() == 3);
  // Three attempts used: no more tries for this version.
  CHECK(!r.allowed("1.3.1", 200000 + 1000000));

  // A new version resets the budget.
  CHECK(r.allowed("1.3.2", 200000 + 1000000));
  r.noteFailure("1.3.2", 200000 + 1000000);
  CHECK(r.attempts() == 1);

  r.noteSuccess();
  CHECK(r.attempts() == 0);
  CHECK(r.allowed("1.3.1", 0));
}

int main() {
  testParse();
  testCompare();
  testValidate();
  testRetryPolicy();
  testUploadSize();

  if (failures == 0) {
    printf("test_ota: all checks passed\n");
    return 0;
  }
  printf("test_ota: %d check(s) failed\n", failures);
  return 1;
}
