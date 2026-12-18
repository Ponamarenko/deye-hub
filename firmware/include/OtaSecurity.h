#pragma once

#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>

// Certificate pinning for production OTA security
// Embedded public key for manifest signature verification
namespace ota {

// Embedded public key for manifest signature verification (PEM format)
constexpr const char* kManifestPublicKey = 
  "-----BEGIN PUBLIC KEY-----\n"
  "MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEA...\n"  // TODO: Replace with actual public key
  "-----END PUBLIC KEY-----\n";

// Certificate pinning for trusted OTA servers
// SHA256 hashes of trusted CA certificates
constexpr const char* kTrustedCAHashes[] = {
  "a1b2c3d4e5f6789012345678901234567890abcdef1234567890abcdef12345678",  // TODO: Add actual CA hashes
  "1234567890abcdef1234567890abcdef1234567890abcdef1234567890abcdef1234",  // TODO: Add actual CA hashes
};

constexpr size_t kTrustedCACount = sizeof(kTrustedCAHashes) / sizeof(kTrustedCAHashes[0]);

// Verify certificate pinning against trusted CA hashes
bool verifyCertificatePinning(const char* certDER, size_t certLen);

// Load CA certificate from LittleFS or embedded data
bool loadTrustedCertificates(WiFiClientSecure& client);

// Verify manifest digital signature using embedded public key
bool verifyManifestSignature(const String& manifestJson, const String& signature);

// Enhanced TLS validation with hostname checking
bool validateTLSCertificate(WiFiClientSecure& client, const String& hostname, const char** certData, size_t certLen);

}  // namespace ota