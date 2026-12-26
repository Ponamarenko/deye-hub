#include "OtaSecurity.h"
#include "../include/OtaSignature.h"
#include <LittleFS.h>
#include <mbedtls/sha256.h>
#include <vector>

// Build-time configuration (optional, empty by default = fail-closed).
#ifndef DEYE_OTA_MANIFEST_PUBKEY_B64
#define DEYE_OTA_MANIFEST_PUBKEY_B64 ""
#endif
#ifndef DEYE_OTA_CA_SHA256
#define DEYE_OTA_CA_SHA256 ""
#endif

namespace ota {

namespace {

constexpr const char* kPubKeyPath = "/certs/ota_pubkey.txt";
constexpr const char* kCaHashPath = "/certs/ota_ca.sha256";
constexpr const char* kCaCertPath = "/certs/ota_ca.crt";

String readTrimmedFile(const char* path, size_t maxLen) {
  File f = LittleFS.open(path, "r");
  if (!f) return "";
  const size_t sz = f.size();
  if (sz == 0 || sz > maxLen) {
    f.close();
    return "";
  }
  String out;
  out.reserve(sz + 1);
  while (f.available()) out += (char)f.read();
  f.close();
  out.trim();
  return out;
}

bool isLowerHex64(const String& s) {
  if (s.length() != 64) return false;
  for (size_t i = 0; i < 64; ++i) {
    const char c = s[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
  }
  return true;
}

String toLowerHex(const uint8_t* data, size_t len) {
  static const char* hex = "0123456789abcdef";
  String out;
  out.reserve(len * 2);
  for (size_t i = 0; i < len; ++i) {
    out += hex[(data[i] >> 4) & 0xF];
    out += hex[data[i] & 0xF];
  }
  return out;
}

}  // namespace

String configuredManifestPublicKey() {
  String key = String(DEYE_OTA_MANIFEST_PUBKEY_B64);
  key.trim();
  if (!key.isEmpty()) return key;
  return readTrimmedFile(kPubKeyPath, 200);
}

bool caPinsConfigured() {
  String pin = String(DEYE_OTA_CA_SHA256);
  pin.trim();
  pin.toLowerCase();
  if (isLowerHex64(pin)) return true;
  String filePin = readTrimmedFile(kCaHashPath, 128);
  filePin.toLowerCase();
  return isLowerHex64(filePin);
}

bool loadTrustedCertificates(WiFiClientSecure& client) {
  String pin = String(DEYE_OTA_CA_SHA256);
  pin.trim();
  pin.toLowerCase();
  if (!isLowerHex64(pin)) {
    pin = readTrimmedFile(kCaHashPath, 128);
    pin.toLowerCase();
  }
  if (!isLowerHex64(pin)) {
    Serial.println("OTA: no CA hash pin configured; refusing TLS (fail-closed)");
    return false;
  }

  File f = LittleFS.open(kCaCertPath, "r");
  if (!f) {
    Serial.println("OTA: CA certificate file missing; refusing TLS");
    return false;
  }
  const size_t caSize = f.size();
  if (caSize == 0 || caSize > 16384) {
    f.close();
    Serial.println("OTA: CA certificate file invalid size");
    return false;
  }
  std::vector<uint8_t> ca(caSize);
  if (f.read(ca.data(), caSize) != caSize) {
    f.close();
    Serial.println("OTA: CA certificate read failed");
    return false;
  }
  f.close();

  uint8_t digest[32];
  mbedtls_sha256(ca.data(), caSize, digest, 0);
  const String actual = toLowerHex(digest, sizeof(digest));
  if (actual != pin) {
    Serial.println("OTA: CA certificate SHA-256 does not match pin; refusing TLS");
    return false;
  }

  File cert = LittleFS.open(kCaCertPath, "r");
  if (!cert) return false;
  const bool loaded = client.loadCACert(cert, caSize);
  cert.close();
  if (!loaded) {
    Serial.println("OTA: failed to load pinned CA certificate");
    return false;
  }
  Serial.println("OTA: pinned CA certificate verified and loaded");
  return true;
}

bool verifyManifestSignature(const String& manifestJson, const String& signatureB64) {
  const String key = configuredManifestPublicKey();
  if (key.isEmpty()) {
    Serial.println("OTA: no manifest public key configured; manifest rejected (fail-closed)");
    return false;
  }
  if (signatureB64.isEmpty()) {
    Serial.println("OTA: empty manifest signature");
    return false;
  }
  const bool ok = verifyEd25519(key.c_str(), manifestJson.c_str(), manifestJson.length(),
                                signatureB64.c_str());
  if (!ok) Serial.println("OTA: manifest signature verification FAILED");
  return ok;
}

bool parseHttpsHost(const String& url, String& host) {
  if (!url.startsWith("https://")) return false;
  String rest = url.substring(8);
  const int slash = rest.indexOf('/');
  if (slash >= 0) rest = rest.substring(0, slash);
  const int at = rest.indexOf('@');
  if (at >= 0) rest = rest.substring(at + 1);   // strip userinfo
  const int colon = rest.indexOf(':');
  if (colon >= 0) rest = rest.substring(0, colon);
  rest.trim();
  if (rest.isEmpty() || rest.indexOf(' ') >= 0) return false;
  host = rest;
  return true;
}

}  // namespace ota
