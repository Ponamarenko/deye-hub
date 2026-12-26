#pragma once

#include "types.h"

namespace deye {

// Budget control for network requests.
//
// Each request type has a cost. If the budget is exceeded, requests are
// delayed or rejected. The budget refills over time.
class Budget {
public:
  // Maximum budget (request units).
  static constexpr uint16_t kMaxBudget = 100;
  // Budget refill rate (units per second).
  static constexpr uint16_t kRefillRate = 10;

  Budget() = default;

  // Check if a request can be made with the given cost.
  bool can_afford(uint16_t cost) const;

  // Deduct cost from budget (returns true if successful).
  bool spend(uint16_t cost);

  // Add time-based refill (call periodically).
  void refill(ClockMs now_ms);

  // Force immediate refill (e.g. after connection).
  void reset();

  // Current budget level.
  uint16_t level() const { return level_; }

  // Time when the budget will be full (for display).
  ClockMs refills_at() const { return refills_at_ms_; }

private:
  uint16_t level_ = kMaxBudget;
  ClockMs refills_at_ms_ = 0;
};

inline bool Budget::can_afford(uint16_t cost) const {
  return level_ >= cost;
}

inline bool Budget::spend(uint16_t cost) {
  if (!can_afford(cost)) return false;
  level_ -= cost;
  return true;
}

inline void Budget::refill(ClockMs now_ms) {
  if (level_ < kMaxBudget) {
    const uint16_t elapsed = static_cast<uint16_t>((now_ms - refills_at_ms_) / 1000);
    if (elapsed > 0) {
      const uint16_t add = elapsed * kRefillRate;
      if (level_ + add > kMaxBudget) {
        level_ = kMaxBudget;
      } else {
        level_ += add;
      }
      refills_at_ms_ = now_ms;
    }
  }
}

inline void Budget::reset() {
  level_ = kMaxBudget;
  refills_at_ms_ = 0;
}

}  // namespace deye