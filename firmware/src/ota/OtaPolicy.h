#pragma once

// Pure OTA rules: version comparison, manifest checks, retry limits.
// Arduino-free so the host tests can exercise it (firmware/test/host).

#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace ota {

constexpr size_t kVersionMax = 24;
constexpr size_t kUrlMax = 192;
constexpr size_t kShaHexLen = 64;

// Accepts "1.3.1" or "v1.3.1". At most 4 numeric parts, each 0..65535.
inline bool parseVersion(const char* text, uint16_t out[4], size_t* parts) {
  if (!text || !*text) return false;
  if (*text == 'v' || *text == 'V') text++;

  uint16_t values[4] = {0, 0, 0, 0};
  size_t n = 0;
  const char* p = text;
  while (true) {
    if (*p < '0' || *p > '9') return false;
    uint32_t v = 0;
    while (*p >= '0' && *p <= '9') {
      v = v * 10 + (uint32_t)(*p - '0');
      if (v > 65535) return false;
      p++;
    }
    if (n >= 4) return false;
    values[n++] = (uint16_t)v;
    if (*p == '\0') break;
    if (*p != '.') return false;
    p++;
  }
  if (parts) *parts = n;
  if (out) memcpy(out, values, sizeof(values));
  return true;
}

// -1, 0 or 1. Unparsable input sorts below anything parsable.
inline int compareVersions(const char* a, const char* b) {
  uint16_t va[4] = {0, 0, 0, 0}, vb[4] = {0, 0, 0, 0};
  const bool oka = parseVersion(a, va, nullptr);
  const bool okb = parseVersion(b, vb, nullptr);
  if (!oka && !okb) return 0;
  if (!oka) return -1;
  if (!okb) return 1;
  for (size_t i = 0; i < 4; i++) {
    if (va[i] != vb[i]) return va[i] < vb[i] ? -1 : 1;
  }
  return 0;
}

inline bool isNewer(const char* candidate, const char* current) {
  return compareVersions(candidate, current) > 0;
}

struct Manifest {
  char version[kVersionMax];
  char url[kUrlMax];
  char sha256[kShaHexLen + 1];
  uint32_t size;
};

enum class UploadSizeReject : uint8_t { None = 0, Empty, SlotUnknown, TooLarge };

inline UploadSizeReject validateUploadSize(uint32_t imageSize, uint32_t slotSize) {
  if (imageSize == 0) return UploadSizeReject::Empty;
  if (slotSize == 0) return UploadSizeReject::SlotUnknown;
  if (imageSize > slotSize) return UploadSizeReject::TooLarge;
  return UploadSizeReject::None;
}

enum class Reject : uint8_t {
  None = 0,
  VersionInvalid,
  NotNewer,
  UrlNotHttps,
  ShaInvalid,
  SizeZero,
  SizeTooBig,
};

inline const char* rejectReason(Reject r) {
  switch (r) {
    case Reject::None: return "ok";
    case Reject::VersionInvalid: return "manifest version is invalid";
    case Reject::NotNewer: return "manifest version is not newer";
    case Reject::UrlNotHttps: return "manifest url must start with https://";
    case Reject::ShaInvalid: return "manifest sha256 must be 64 hex chars";
    case Reject::SizeZero: return "manifest size is missing";
    case Reject::SizeTooBig: return "firmware is larger than the OTA slot";
  }
  return "unknown";
}

inline bool isHex64(const char* s) {
  if (!s || strlen(s) != kShaHexLen) return false;
  for (size_t i = 0; i < kShaHexLen; i++) {
    const char c = s[i];
    const bool digit = c >= '0' && c <= '9';
    const bool lower = c >= 'a' && c <= 'f';
    const bool upper = c >= 'A' && c <= 'F';
    if (!digit && !lower && !upper) return false;
  }
  return true;
}

// slotSize is ESP.getFreeSketchSpace(); a 0 means "unknown", which still allows
// a manifest with a sane size.
inline Reject validateManifest(const Manifest& m, const char* currentVersion, uint32_t slotSize) {
  if (!parseVersion(m.version, nullptr, nullptr)) return Reject::VersionInvalid;
  if (currentVersion && !isNewer(m.version, currentVersion)) return Reject::NotNewer;
  if (strncmp(m.url, "https://", 8) != 0) return Reject::UrlNotHttps;
  if (!isHex64(m.sha256)) return Reject::ShaInvalid;
  if (m.size == 0) return Reject::SizeZero;
  if (slotSize != 0 && m.size > slotSize) return Reject::SizeTooBig;
  return Reject::None;
}

// Three attempts per version, then a growing cooldown: 30 s, 2 min, 5 min.
class RetryPolicy {
 public:
  static constexpr uint8_t kMaxAttempts = 3;

  void noteFailure(const char* version, uint32_t nowMs) {
    if (!version) return;
    if (strncmp(version, version_, sizeof(version_) - 1) != 0) {
      strncpy(version_, version, sizeof(version_) - 1);
      version_[sizeof(version_) - 1] = '\0';
      attempts_ = 0;
    }
    if (attempts_ < 255) attempts_++;
    nextTryMs_ = nowMs + cooldownMs(attempts_);
  }

  void noteSuccess() {
    attempts_ = 0;
    nextTryMs_ = 0;
    version_[0] = '\0';
  }

  // true when another attempt for this version is allowed now.
  bool allowed(const char* version, uint32_t nowMs) const {
    if (!version || strncmp(version, version_, sizeof(version_) - 1) != 0) return true;
    if (attempts_ >= kMaxAttempts) return false;
    return (int32_t)(nowMs - nextTryMs_) >= 0;
  }

  uint8_t attempts() const { return attempts_; }
  uint32_t nextTryAt() const { return nextTryMs_; }

 private:
  static uint32_t cooldownMs(uint8_t attempt) {
    switch (attempt) {
      case 0: return 0;
      case 1: return 30000;
      case 2: return 120000;
      default: return 300000;
    }
  }

  char version_[kVersionMax] = {0};
  uint8_t attempts_ = 0;
  uint32_t nextTryMs_ = 0;
};

}  // namespace ota
