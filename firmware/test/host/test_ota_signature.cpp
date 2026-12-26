// Host tests for the production Ed25519 manifest verification path.
// Uses a fixed TEST seed only; no production key material is present.
#include "../include/OtaSignature.h"
#include <cassert>
#include <iostream>
#include <string>

static std::string b64(const uint8_t* data, size_t len) {
  char buf[256];
  sodium_bin2base64(buf, sizeof(buf), data, len, sodium_base64_VARIANT_ORIGINAL);
  return std::string(buf);
}

int main() {
  assert(sodium_init() >= 0);

  uint8_t seed[32];
  for (size_t i = 0; i < sizeof(seed); ++i) seed[i] = (uint8_t)i;
  uint8_t pk[32];
  uint8_t sk[64];
  assert(crypto_sign_seed_keypair(pk, sk, seed) == 0);

  const char* manifest =
      "{\"version\":\"1.5.49\",\"url\":\"https://ota.example/fw.bin\","
      "\"sha256\":\"9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08\","
      "\"size\":1400000}";
  uint8_t sig[64];
  assert(crypto_sign_detached(sig, nullptr, (const uint8_t*)manifest,
                              strlen(manifest), sk) == 0);

  const std::string pubB64 = b64(pk, sizeof(pk));
  const std::string sigB64 = b64(sig, sizeof(sig));

  // Valid signature accepted.
  assert(ota::verifyEd25519(pubB64.c_str(), manifest, strlen(manifest), sigB64.c_str()));

  // Tampered manifest rejected.
  std::string tampered = manifest;
  tampered[tampered.find("1400000")] = '9';
  assert(!ota::verifyEd25519(pubB64.c_str(), tampered.c_str(), tampered.size(), sigB64.c_str()));

  // Corrupted signature rejected.
  std::string badSig = sigB64;
  badSig[0] = (badSig[0] == 'A') ? 'B' : 'A';
  assert(!ota::verifyEd25519(pubB64.c_str(), manifest, strlen(manifest), badSig.c_str()));

  // Unknown public key rejected.
  uint8_t seed2[32];
  for (size_t i = 0; i < sizeof(seed2); ++i) seed2[i] = (uint8_t)(i + 32);
  uint8_t pk2[32];
  uint8_t sk2[64];
  assert(crypto_sign_seed_keypair(pk2, sk2, seed2) == 0);
  const std::string otherPub = b64(pk2, sizeof(pk2));
  assert(!ota::verifyEd25519(otherPub.c_str(), manifest, strlen(manifest), sigB64.c_str()));

  // Malformed inputs rejected (fail-closed).
  assert(!ota::verifyEd25519("", manifest, strlen(manifest), sigB64.c_str()));
  assert(!ota::verifyEd25519(pubB64.c_str(), manifest, strlen(manifest), "not-base64!"));
  assert(!ota::verifyEd25519(pubB64.c_str(), manifest, strlen(manifest), ""));

  std::cout << "ota signature: valid accepted; tampered/corrupt/unknown/malformed rejected PASS\n";
  return 0;
}