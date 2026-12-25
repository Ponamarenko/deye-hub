#pragma once

#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>

// OTA trust configuration and verification.
//
// Fail-closed rules:
//  - The Ed25519 manifest public key comes from configuration, not source:
//    build flag DEYE_OTA_MANIFEST_PUBKEY_B64, or /certs/ota_pubkey.txt on
//    LittleFS (base64 of the raw 32-byte key). If neither is set, every
//    manifest is rejected.
//  - The pinned SHA-256 of the OTA CA certificate comes from configuration:
//    build flag DEYE_OTA_CA_SHA256 (64 hex chars), or /certs/ota_ca.sha256
//    on LittleFS. If no pin is set, OTA is rejected.
//  - The CA certificate itself lives in /certs/ota_ca.crt; its SHA-256 must
//    match a pin before it is handed to WiFiClientSecure.
namespace ota {

// Returns the configured manifest public key (base64) or "" if not set.
String configuredManifestPublicKey();

// Returns true if at least one CA SHA-256 pin is configured.
bool caPinsConfigured();

// Loads /certs/ota_ca.crt, checks its SHA-256 against the configured pins and
// only then installs it into the TLS client. Chain/hostname/expiry checks are
// then enforced by mbedtls during the handshake.
bool loadTrustedCertificates(WiFiClientSecure& client);

// Verifies the manifest signature with the configured public key.
bool verifyManifestSignature(const String& manifestJson, const String& signatureB64);

// Extracts the host name from an https:// URL and validates it is well-formed.
bool parseHttpsHost(const String& url, String& host);

}  // namespace ota