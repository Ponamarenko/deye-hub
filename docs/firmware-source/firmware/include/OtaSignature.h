// Pure Ed25519 signature verification for the OTA manifest (no Arduino types).
// Shared by the firmware (production verification) and host tests.
//
// Signing contract (publisher signing process):
//   The signed bytes are the exact raw HTTP response body of the manifest in
//   its canonical form: compact JSON with keys in fixed order and no whitespace
//   outside strings. The publisher signs those bytes with its Ed25519 private
//   key; the firmware verifies them with the embedded public key before it
//   parses the JSON at all.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sodium.h>

namespace ota {

// Decodes RFC 4648 base64 (no URL-safe alphabet, optional '=' padding).
// Returns true when the decoded length equals expectedLen and fits maxOut.
inline bool base64DecodeExact(const char* in, size_t inLen, uint8_t* out,
                              size_t outCap, size_t expectedLen) {
  if (!in || !out) return false;
  static const char tbl[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t o = 0;
  uint32_t acc = 0;
  int bits = 0;
  for (size_t i = 0; i < inLen; ++i) {
    const char c = in[i];
    if (c == '=' || c == '\r' || c == '\n' || c == ' ') continue;
    const char* p = strchr(tbl, c);
    if (!p) return false;
    acc = (acc << 6) | (uint32_t)(p - tbl);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (o >= outCap) return false;
      out[o++] = (uint8_t)((acc >> bits) & 0xFF);
    }
  }
  return o == expectedLen;
}

// Verifies a base64 Ed25519 signature over `manifest` bytes.
// Fail-closed: any malformed key/signature or missing crypto returns false.
inline bool verifyEd25519(const char* publicKeyB64, const char* manifest,
                          size_t manifestLen, const char* signatureB64) {
  if (!publicKeyB64 || !manifest || !signatureB64) return false;
  uint8_t pub[32];
  uint8_t sig[64];
  if (!base64DecodeExact(publicKeyB64, strlen(publicKeyB64), pub, sizeof(pub), 32))
    return false;
  if (!base64DecodeExact(signatureB64, strlen(signatureB64), sig, sizeof(sig), 64))
    return false;
  return crypto_sign_verify_detached(sig, (const uint8_t*)manifest, manifestLen, pub) == 0;
}

}  // namespace ota