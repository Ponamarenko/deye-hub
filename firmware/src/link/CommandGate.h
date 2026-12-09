#pragma once

// Admission control for MQTT commands.
//
// A command is accepted only when its HMAC-SHA256 signature matches, its
// timestamp is inside a short window, and its cmd_id was not used before.
// Time comes from the caller (unix seconds and millis), so the policy stays
// pure and testable on a PC.
//
// Modes:
//   secret empty, sig not required  -> legacy unsigned mode (NotRequired)
//   secret empty, sig required      -> every command is refused (NoSecret)
//   secret set                      -> signatures are mandatory (Ok/...)

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "LinkCrypto.h"

namespace devlink {

enum class Verdict : uint8_t {
  Ok = 0,
  NotRequired,
  NoSecret,
  MissingSignature,
  BadSignature,
  NoClock,
  Expired,
  Replay,
};

inline const char* verdictReason(Verdict v) {
  switch (v) {
    case Verdict::Ok: return "ok";
    case Verdict::NotRequired: return "signature not required";
    case Verdict::NoSecret: return "no link secret configured";
    case Verdict::MissingSignature: return "missing signature";
    case Verdict::BadSignature: return "bad signature";
    case Verdict::NoClock: return "clock not set (NTP), signed commands refused";
    case Verdict::Expired: return "timestamp outside window";
    case Verdict::Replay: return "duplicate cmd_id";
  }
  return "unknown";
}

class CommandGate {
 public:
  static constexpr size_t kSecretMax = 64;
  static constexpr size_t kIdMax = 27;
  static constexpr size_t kSeenSlots = 8;
  static constexpr uint32_t kWindowSec = 300;
  static constexpr uint32_t kSeenTtlMs = 600000;

  // Copies the secret; call again after a config change.
  void configure(const char* secret, bool requireSignature) {
    secretLen_ = 0;
    secret_[0] = '\0';
    if (secret && *secret) {
      size_t n = strlen(secret);
      if (n > kSecretMax) n = kSecretMax;
      memcpy(secret_, secret, n);
      secret_[n] = '\0';
      secretLen_ = (uint8_t)n;
    }
    required_ = requireSignature;
  }

  bool signatureRequired() const { return required_ || secretLen_ > 0; }
  bool hasSecret() const { return secretLen_ > 0; }

  // nowUnix == 0 means the clock is not set yet.
  Verdict authorize(const char* cmdId, uint32_t ts, const char* canonical,
                    const char* sigHex, uint32_t nowUnix, uint32_t nowMs) {
    if (secretLen_ == 0) {
      return required_ ? Verdict::NoSecret : Verdict::NotRequired;
    }
    if (!sigHex || !*sigHex) return Verdict::MissingSignature;
    if (!canonical) return Verdict::BadSignature;
    if (nowUnix < 1600000000u) return Verdict::NoClock;

    // Compare as signed 64-bit: a device clock slightly behind must not wrap.
    const int64_t delta = (int64_t)nowUnix - (int64_t)ts;
    if (ts == 0 || delta > (int64_t)kWindowSec || delta < -(int64_t)kWindowSec) {
      return Verdict::Expired;
    }
    if (isReplay(cmdId, nowMs)) return Verdict::Replay;
    if (!verifyHmacHex(secret_, canonical, sigHex)) return Verdict::BadSignature;

    remember(cmdId, nowMs);
    return Verdict::Ok;
  }

  bool isReplay(const char* cmdId, uint32_t nowMs) const {
    if (!cmdId || !*cmdId) return false;
    for (size_t i = 0; i < kSeenSlots; i++) {
      if (seen_[i].id[0] == '\0') continue;
      if (nowMs - seen_[i].ms >= kSeenTtlMs) continue;
      if (strncmp(seen_[i].id, cmdId, kIdMax) == 0) return true;
    }
    return false;
  }

  void remember(const char* cmdId, uint32_t nowMs) {
    if (!cmdId || !*cmdId) return;
    Seen& slot = seen_[next_];
    strncpy(slot.id, cmdId, kIdMax);
    slot.id[kIdMax] = '\0';
    slot.ms = nowMs;
    next_ = (uint8_t)((next_ + 1) % kSeenSlots);
  }

  void reset() {
    memset(seen_, 0, sizeof(seen_));
    next_ = 0;
  }

 private:
  struct Seen {
    char id[kIdMax + 1];
    uint32_t ms;
  };

  char secret_[kSecretMax + 1] = {0};
  uint8_t secretLen_ = 0;
  bool required_ = false;
  Seen seen_[kSeenSlots] = {};
  uint8_t next_ = 0;
};

}  // namespace devlink
