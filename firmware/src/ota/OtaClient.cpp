#include "OtaClient.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <esp_ota_ops.h>

#include "../link/LinkCrypto.h"
#include "version.h"
#include "../network/NetworkManager.h"

extern void setLoggerAutoConfigOtaBusy(bool busy);
extern NetworkManager network;

namespace {

constexpr uint32_t kCheckIntervalMs = 6UL * 60 * 60 * 1000;  // 6 hours
constexpr uint32_t kHttpTimeoutMs = 15000;
constexpr size_t kChunk = 1024;

bool hexEqualsDigest(const char* hex, const uint8_t digest[32]) {
  uint8_t expected[32];
  size_t len = 0;
  if (!devlink::fromHex(hex, expected, sizeof(expected), &len) || len != 32) return false;
  return devlink::constantTimeEqual(expected, digest, sizeof(expected));
}

struct TlsActivityGuard {
  volatile bool& active;
  ~TlsActivityGuard() { active = false; }
};
struct TlsCoordinatorGuard {
  NetworkManager& manager;
  bool active;
  ~TlsCoordinatorGuard() { if (active) manager.endExclusiveTlsSession(); }
};

void copyField(char* dst, size_t cap, const char* src) {
  if (!src) {
    dst[0] = '\0';
    return;
  }
  strncpy(dst, src, cap - 1);
  dst[cap - 1] = '\0';
}

}  // namespace

OtaClient::OtaClient(ConfigManager& config) : config(config) {}

void OtaClient::beginHttp(HTTPClient& http, WiFiClientSecure& secure, const String& url) {
  http.setTimeout(kHttpTimeoutMs);
  http.setConnectTimeout(kHttpTimeoutMs);
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (url.startsWith("https://")) {
    // No CA bundle on the board; integrity comes from the SHA-256 in the
    // manifest, authenticity of the manifest relies on the network.
    secure.setInsecure();
    http.begin(secure, url);
  } else {
    http.begin(url);
  }
}

bool OtaClient::fetchManifest(const String& url, ota::Manifest& out, String& error) {
  const bool useTls = url.startsWith("https://");
  String admissionError;
  if (useTls && !network.beginExclusiveTlsSession(admissionError)) {
    error = admissionError;
    return false;
  }
  TlsCoordinatorGuard tlsCoordinator{network, useTls};
  tlsSessionActive = useTls;
  TlsActivityGuard tlsGuard{tlsSessionActive};
  WiFiClientSecure secure;
  HTTPClient http;
  beginHttp(http, secure, url);
  http.addHeader("X-Device-Id", config.getMqttClientId());
  http.addHeader("X-Fw-Version", DEYE_HUB_VERSION);
  http.addHeader("Accept", "application/json");

  const int code = http.GET();
  if (code != 200) {
    error = "manifest HTTP " + String(code);
    http.end();
    return false;
  }
  const String body = http.getString();
  http.end();

  StaticJsonDocument<512> doc;
  const DeserializationError parse = deserializeJson(doc, body);
  if (parse) {
    error = String("manifest JSON: ") + parse.c_str();
    return false;
  }

  memset(&out, 0, sizeof(out));
  copyField(out.version, sizeof(out.version), doc["version"] | "");
  copyField(out.url, sizeof(out.url), doc["url"] | "");
  copyField(out.sha256, sizeof(out.sha256), doc["sha256"] | "");
  out.size = doc["size"] | (uint32_t)0;

  const ota::Reject reject =
      ota::validateManifest(out, DEYE_HUB_VERSION, ESP.getFreeSketchSpace());
  if (reject != ota::Reject::None) {
    error = ota::rejectReason(reject);
    return false;
  }
  return true;
}

bool OtaClient::checkNow(String& message) {
  const String url = config.getOtaManifestUrl();
  if (url.isEmpty()) {
    lastError = "ota_manifest_url is empty";
    message = lastError;
    return false;
  }

  setLoggerAutoConfigOtaBusy(true);
  state = "checking";
  ota::Manifest fresh = {};
  String error;
  if (!fetchManifest(url, fresh, error)) {
    state = "failed";
    lastError = error;
    retry.noteFailure(fresh.version, millis());
    message = error;
    Serial.printf("OTA: manifest rejected: %s\n", error.c_str());
    return false;
  }

  manifest = fresh;
  state = "ready";
  lastError = "";
  message = String("version ") + manifest.version + " available";
  Serial.printf("OTA: manifest ok, version %s, %u bytes\n", manifest.version,
                (unsigned)manifest.size);
  return true;
}

bool OtaClient::install(const String& url, uint32_t expectedSize, const char* sha256Hex,
                        String& error) {
  if (!ota::isHex64(sha256Hex)) {
    error = "sha256 must be 64 hex chars";
    return false;
  }

  const bool useTls = url.startsWith("https://");
  String admissionError;
  if (useTls && !network.beginExclusiveTlsSession(admissionError)) {
    error = admissionError;
    return false;
  }
  TlsCoordinatorGuard tlsCoordinator{network, useTls};
  tlsSessionActive = useTls;
  TlsActivityGuard tlsGuard{tlsSessionActive};
  WiFiClientSecure secure;
  HTTPClient http;
  beginHttp(http, secure, url);
  http.addHeader("X-Device-Id", config.getMqttClientId());
  http.addHeader("X-Fw-Version", DEYE_HUB_VERSION);

  const int code = http.GET();
  if (code != 200) {
    error = "firmware HTTP " + String(code);
    http.end();
    return false;
  }

  const int advertised = http.getSize();
  if (advertised > 0 && expectedSize != 0 && (uint32_t)advertised != expectedSize) {
    error = "size mismatch: server " + String(advertised) + ", manifest " + String(expectedSize);
    http.end();
    return false;
  }
  // A command may carry no size: trust the response length then.
  const uint32_t target = expectedSize != 0 ? expectedSize : (uint32_t)advertised;
  if (target == 0) {
    error = "unknown firmware size";
    http.end();
    return false;
  }
  if (target > ESP.getFreeSketchSpace()) {
    error = "firmware is larger than the OTA slot";
    http.end();
    return false;
  }

  if (!Update.begin(target, U_FLASH)) {
    error = String("Update.begin: ") + Update.errorString();
    http.end();
    return false;
  }

  state = "downloading";
  devlink::Sha256 hash;
  uint8_t buf[kChunk];
  uint32_t written = 0;
  WiFiClient* stream = http.getStreamPtr();
  uint32_t idleMs = 0;

  while (written < target) {
    const size_t avail = stream->available();
    if (avail == 0) {
      if (!http.connected()) break;
      if (idleMs > kHttpTimeoutMs) {
        error = "download stalled";
        break;
      }
      delay(10);
      idleMs += 10;
      continue;
    }
    idleMs = 0;
    const size_t want = avail < sizeof(buf) ? avail : sizeof(buf);
    const size_t got = stream->readBytes(buf, want);
    if (got == 0) break;
    if (Update.write(buf, got) != got) {
      error = String("flash write: ") + Update.errorString();
      break;
    }
    hash.update(buf, got);
    written += (uint32_t)got;
    if (written % (64 * 1024) < got) {
      Serial.printf("OTA: %u / %u KB\n", (unsigned)(written / 1024), (unsigned)(target / 1024));
    }
  }

  if (error.isEmpty() && written != target) {
    error = "short download: " + String(written) + " of " + String(target);
  }

  uint8_t digest[32];
  hash.finish(digest);
  if (error.isEmpty() && !hexEqualsDigest(sha256Hex, digest)) {
    error = "sha256 mismatch";
  }

  if (!error.isEmpty()) {
    Update.abort();
    http.end();
    state = "failed";
    lastError = error;
    Serial.printf("OTA: install failed: %s\n", error.c_str());
    return false;
  }

  if (!Update.end(true)) {
    error = String("Update.end: ") + Update.errorString();
    http.end();
    state = "failed";
    lastError = error;
    return false;
  }
  http.end();

  state = "installed";
  lastError = "";
  Serial.printf("OTA: %u bytes written, restarting\n", (unsigned)written);
  return true;
}

bool OtaClient::applyFromUrl(const String& url, const String& sha256Hex, const String& version,
                             String& error) {
  if (url.isEmpty() || !url.startsWith("https://")) {
    error = "url must start with https://";
    return false;
  }
  if (!version.isEmpty() && !ota::isNewer(version.c_str(), DEYE_HUB_VERSION)) {
    error = "version is not newer than " DEYE_HUB_VERSION;
    return false;
  }
  if (!retry.allowed(version.c_str(), millis())) {
    error = "too many attempts for this version, try later";
    return false;
  }

  state = "downloading";
  // The command carries no size; install() takes it from the response and the
  // SHA-256 still decides whether the image is activated.
  const bool ok = install(url, 0, sha256Hex.c_str(), error);
  setLoggerAutoConfigOtaBusy(false);
  return ok;
}

void OtaClient::loop() {
  const String url = config.getOtaManifestUrl();
  if (url.isEmpty()) return;
  if (WiFi.status() != WL_CONNECTED) return;
  if (lastCheckMs != 0 && millis() - lastCheckMs < kCheckIntervalMs) return;
  lastCheckMs = millis();

  String message;
  if (!checkNow(message)) return;
  if (!retry.allowed(manifest.version, millis())) return;

  String error;
  if (!applyFromUrl(manifest.url, manifest.sha256, manifest.version, error)) {
    retry.noteFailure(manifest.version, millis());
    Serial.printf("OTA: apply failed: %s\n", error.c_str());
  }
}
