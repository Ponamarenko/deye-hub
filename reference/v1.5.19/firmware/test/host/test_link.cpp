// Host tests for the pure link code (no Arduino). Run with firmware/test/host/run.sh.

#include <stdio.h>
#include <string.h>

#include "link/CanonicalParams.h"
#include "link/CommandGate.h"
#include "link/LinkCrypto.h"

static int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);              \
      failures++;                                                         \
    }                                                                     \
  } while (0)

static void testSha256() {
  uint8_t digest[32];
  char hex[65];
  devlink::sha256("abc", 3, digest);
  devlink::toHex(digest, sizeof(digest), hex);
  CHECK(strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);

  // Empty input.
  devlink::sha256("", 0, digest);
  devlink::toHex(digest, sizeof(digest), hex);
  CHECK(strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);

  // Multi-block input (> 64 bytes).
  const char* longText = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  devlink::sha256(longText, strlen(longText), digest);
  devlink::toHex(digest, sizeof(digest), hex);
  CHECK(strcmp(hex, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") == 0);
}

static void testHmac() {
  // RFC 4231 test case 2.
  uint8_t mac[32];
  char hex[65];
  const char* msg = "what do ya want for nothing?";
  devlink::hmacSha256Raw((const uint8_t*)"Jefe", 4, (const uint8_t*)msg, strlen(msg), mac);
  devlink::toHex(mac, sizeof(mac), hex);
  CHECK(strcmp(hex, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843") == 0);

  CHECK(devlink::verifyHmacHex("Jefe", msg, hex));
  CHECK(!devlink::verifyHmacHex("Jefo", msg, hex));
  CHECK(!devlink::verifyHmacHex("Jefe", "what do ya want for nothing", hex));
  CHECK(!devlink::verifyHmacHex("Jefe", msg, "zz"));
  CHECK(!devlink::verifyHmacHex("Jefe", msg, "5bdcc146"));  // short digest
}

static void testFromHex() {
  uint8_t buf[4];
  size_t n = 0;
  CHECK(devlink::fromHex("00ff10AB", buf, sizeof(buf), &n));
  CHECK(n == 4 && buf[0] == 0x00 && buf[1] == 0xFF && buf[2] == 0x10 && buf[3] == 0xAB);
  CHECK(!devlink::fromHex("abc", buf, sizeof(buf), &n));
  CHECK(!devlink::fromHex("gg", buf, sizeof(buf), &n));
  CHECK(!devlink::fromHex("0011223344", buf, sizeof(buf), &n));
}

static void testCanonicalParams() {
  devlink::CanonicalParams p;
  p.clear();
  CHECK(p.addInt("amps", 60));
  CHECK(p.addBool("enable", true));
  CHECK(p.addStr("mode", "zero_export"));

  char out[128];
  const size_t used = p.render(out, sizeof(out));
  CHECK(used == strlen("amps=60&enable=true&mode=zero_export"));
  CHECK(strcmp(out, "amps=60&enable=true&mode=zero_export") == 0);

  // Unsorted input still renders in the same order.
  devlink::CanonicalParams q;
  q.clear();
  q.addStr("mode", "zero_export");
  q.addBool("enable", true);
  q.addInt("amps", 60);
  char out2[128];
  q.render(out2, sizeof(out2));
  CHECK(strcmp(out, out2) == 0);

  // Short buffer must report the full size and stay NUL-terminated.
  char small[10];
  const size_t need = p.render(small, sizeof(small));
  CHECK(need >= strlen("amps=60&enable=true&mode=zero_export"));
  CHECK(strlen(small) < sizeof(small));

  // Too many params is an error, not silent truncation.
  devlink::CanonicalParams many;
  many.clear();
  for (int i = 0; i < (int)devlink::kMaxParams; i++) {
    char key[8];
    snprintf(key, sizeof(key), "k%d", i);
    CHECK(many.addInt(key, i));
  }
  CHECK(!many.addInt("overflow", 1));
  CHECK(!many.ok());

  // Strings with separators are refused: they would make the text ambiguous.
  devlink::CanonicalParams bad;
  bad.clear();
  CHECK(!bad.addStr("a", "x&y"));
  CHECK(!bad.ok());
}

static void testGateModes() {
  devlink::CommandGate gate;
  gate.configure("", false);
  CHECK(gate.authorize("c1", 0, "v1|x", "", 0, 0) == devlink::Verdict::NotRequired);

  gate.configure("", true);
  CHECK(gate.authorize("c1", 0, "v1|x", "", 1700000000u, 0) == devlink::Verdict::NoSecret);

  gate.configure("s3cret", false);
  CHECK(gate.signatureRequired());
  CHECK(gate.authorize("c1", 1700000000u, "v1|x", "", 1700000000u, 0) ==
        devlink::Verdict::MissingSignature);
  CHECK(gate.authorize("c1", 0, "v1|x", "deadbeef", 0, 0) == devlink::Verdict::NoClock);
}

static void testGateSignatureAndReplay() {
  devlink::CommandGate gate;
  gate.configure("s3cret", true);

  const char* canonical = "v1|deye-1A2B3C|c7a1b2c3|1700000000|set_grid_charge|enable=true";
  uint8_t mac[32];
  char sig[65];
  devlink::hmacSha256Raw((const uint8_t*)"s3cret", 6, (const uint8_t*)canonical,
                      strlen(canonical), mac);
  devlink::toHex(mac, sizeof(mac), sig);

  CHECK(gate.authorize("c7a1b2c3", 1700000000u, canonical, sig, 1700000010u, 1000) ==
        devlink::Verdict::Ok);
  // The same command again is a replay.
  CHECK(gate.authorize("c7a1b2c3", 1700000000u, canonical, sig, 1700000010u, 2000) ==
        devlink::Verdict::Replay);

  // Old timestamp is refused even with a valid signature.
  const char* old = "v1|deye-1A2B3C|c7a1b2c4|1699990000|set_grid_charge|enable=true";
  devlink::hmacSha256Raw((const uint8_t*)"s3cret", 6, (const uint8_t*)old, strlen(old), mac);
  devlink::toHex(mac, sizeof(mac), sig);
  CHECK(gate.authorize("c7a1b2c4", 1699990000u, old, sig, 1700000010u, 3000) ==
        devlink::Verdict::Expired);

  // A future timestamp beyond the window is refused too.
  CHECK(gate.authorize("c7a1b2c5", 1700009999u, old, sig, 1700000010u, 4000) ==
        devlink::Verdict::Expired);

  // Tampered text fails.
  const char* tampered = "v1|deye-1A2B3C|c7a1b2c9|1700000000|set_grid_charge|enable=false";
  CHECK(gate.authorize("c7a1b2c9", 1700000000u, tampered, sig, 1700000010u, 5000) ==
        devlink::Verdict::BadSignature);
}

static void testGateReplayWindowExpires() {
  devlink::CommandGate gate;
  gate.configure("s3cret", true);
  const char* canonical = "v1|d|c|1700000000|ping|";
  uint8_t mac[32];
  char sig[65];
  devlink::hmacSha256Raw((const uint8_t*)"s3cret", 6, (const uint8_t*)canonical,
                      strlen(canonical), mac);
  devlink::toHex(mac, sizeof(mac), sig);

  CHECK(gate.authorize("c", 1700000000u, canonical, sig, 1700000000u, 1000) ==
        devlink::Verdict::Ok);
  CHECK(gate.isReplay("c", 1000 + devlink::CommandGate::kSeenTtlMs - 1));
  CHECK(!gate.isReplay("c", 1000 + devlink::CommandGate::kSeenTtlMs));
}

int main() {
  testSha256();
  testHmac();
  testFromHex();
  testCanonicalParams();
  testGateModes();
  testGateSignatureAndReplay();
  testGateReplayWindowExpires();

  if (failures == 0) {
    printf("test_link: all checks passed\n");
    return 0;
  }
  printf("test_link: %d check(s) failed\n", failures);
  return 1;
}
