#pragma once

// When to open the backup access point, when to close it.
//
// The board is a station first. A second network exists only to get back in
// when the station link is lost for long enough, or when five connects in a row
// failed. The AP closes itself shortly after the station link returns.
//
// Arduino-free: the host tests drive it with a fake clock.

#include <stdint.h>
#include <stddef.h>

namespace wifi {

struct Settings {
  bool enabled = true;
  uint8_t maxFailures = 5;          // failed connects in a row
  uint32_t downTimeoutMs = 300000;  // 5 min without the station link
  uint32_t holdMs = 600000;         // 10 min AP after the link is back
};

enum class Action : uint8_t { None, Start, Stop };

inline const char* actionName(Action a) {
  switch (a) {
    case Action::None: return "none";
    case Action::Start: return "start";
    case Action::Stop: return "stop";
  }
  return "none";
}

class FallbackPolicy {
 public:
  void configure(const Settings& s) { settings_ = s; }
  const Settings& settings() const { return settings_; }

  // One station connect try finished. A failure adds to the streak.
  void noteAttempt(bool ok, uint32_t nowMs) {
    lastAttemptMs_ = nowMs;
    if (ok) {
      failures_ = 0;
      return;
    }
    if (failures_ < 255) failures_++;
  }

  void noteLinkLost(uint32_t nowMs) {
    if (downSinceMs_ == 0) downSinceMs_ = nowMs;
  }

  void noteLinkUp(uint32_t nowMs) {
    downSinceMs_ = 0;
    lastUpMs_ = nowMs;
  }

  // Manual "let me in" request: keeps the AP up for holdMs even with a link.
  void requestRecovery(uint32_t nowMs) {
    recovery_ = true;
    recoveryUntilMs_ = nowMs + settings_.holdMs;
  }

  bool inRecovery(uint32_t nowMs) const { return recovery_ && nowMs < recoveryUntilMs_; }

  Action decide(uint32_t nowMs, bool staConnected, bool apRunning) const {
    if (!settings_.enabled && !inRecovery(nowMs)) {
      return apRunning ? Action::Stop : Action::None;
    }

    if (inRecovery(nowMs)) {
      return apRunning ? Action::None : Action::Start;
    }

    if (staConnected) {
      if (!apRunning) return Action::None;
      if (lastUpMs_ != 0 && nowMs - lastUpMs_ >= settings_.holdMs) return Action::Stop;
      return Action::None;
    }

    if (apRunning) return Action::None;
    if (failures_ >= settings_.maxFailures) return Action::Start;
    if (downSinceMs_ != 0 && nowMs - downSinceMs_ >= settings_.downTimeoutMs) return Action::Start;
    return Action::None;
  }

  uint8_t failures() const { return failures_; }
  uint32_t downSince() const { return downSinceMs_; }
  uint32_t lastUp() const { return lastUpMs_; }

 private:
  Settings settings_ = {};
  uint8_t failures_ = 0;
  uint32_t downSinceMs_ = 0;
  uint32_t lastUpMs_ = 0;
  uint32_t lastAttemptMs_ = 0;
  bool recovery_ = false;
  uint32_t recoveryUntilMs_ = 0;
};

}  // namespace wifi
