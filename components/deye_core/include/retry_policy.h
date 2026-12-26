#pragma once

#include "types.h"

namespace deye {

// Retry policy for the link automaton (pure, timer-free).
//
// Rule (R5): on any timeout -> close connection -> pause kReconnectCooldownMs
// -> one new attempt. No retries on the same session. A second block timeout
// in a cycle marks the block as unread.
//
// All functions take `now_ms` as a parameter; the caller owns the clock.
class RetryPolicy {
public:
  // Cooldown after a timeout before a new connection attempt (ms).
  static constexpr ClockMs kReconnectCooldownMs = 1000;
  // Maximum number of block retry attempts per cycle.
  static constexpr uint8_t kMaxBlockAttempts = 1;

  RetryPolicy() = default;

  // Record a timeout for a block. Returns true if a retry is allowed now
  // (after cooldown + new connection), false if the block is exhausted.
  bool note_timeout(ClockMs now_ms);

  // Record a successful block read (resets the retry state).
  void note_success();

  // Is the cooldown still active at now_ms?
  bool cooldown_active(ClockMs now_ms) const;

  // Time (ms) when the cooldown ends.
  ClockMs cooldown_until() const { return cooldown_until_ms_; }

  // Number of attempts already made for the current block.
  uint8_t attempts() const { return attempts_; }

  // Whether the current block is exhausted (no more retries allowed).
  bool exhausted() const { return attempts_ >= kMaxBlockAttempts; }

  // Reset for a new block cycle.
  void reset_block();

private:
  ClockMs cooldown_until_ms_ = 0;
  uint8_t attempts_ = 0;
};

inline bool RetryPolicy::note_timeout(ClockMs now_ms) {
  if (attempts_ >= kMaxBlockAttempts) return false;
  cooldown_until_ms_ = now_ms + kReconnectCooldownMs;
  ++attempts_;
  return true;
}

inline void RetryPolicy::note_success() {
  cooldown_until_ms_ = 0;
  attempts_ = 0;
}

inline bool RetryPolicy::cooldown_active(ClockMs now_ms) const {
  return cooldown_until_ms_ != 0 && now_ms < cooldown_until_ms_;
}

inline void RetryPolicy::reset_block() {
  cooldown_until_ms_ = 0;
  attempts_ = 0;
}

}  // namespace deye
