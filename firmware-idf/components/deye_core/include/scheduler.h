#pragma once

#include "types.h"
#include <array>
#include <cstdint>

namespace deye {

// Request priority levels.
enum class Priority : uint8_t {
  kCritical = 0,  // Immediate (e.g. device status)
  kHigh = 1,      // Important (e.g. power data)
  kNormal = 2,     // Regular updates
  kLow = 3,       // Background (e.g. historical data)
};

// Request entry for the scheduler.
struct ScheduledRequest {
  uint16_t reg_addr;
  Priority priority;
  ClockMs next_request_ms;
  ClockMs interval_ms;
};

// Scheduler for periodic register polling.
//
// Manages multiple register requests with different priorities and intervals.
// Uses a priority queue to ensure high-priority requests are served first.
class Scheduler {
public:
  Scheduler() = default;

  // Add a register to poll (returns false if already exists).
  // If now_ms is 0, first execution is at interval_ms, otherwise at now_ms + interval_ms.
  bool add_request(uint16_t reg_addr, Priority priority, ClockMs interval_ms, ClockMs now_ms = 0);

  // Remove a register from polling.
  void remove_request(uint16_t reg_addr);

  // Get the next request to execute (returns false if none ready).
  bool get_next_request(ClockMs now_ms, uint16_t* reg_addr_out, Priority* priority_out);

  // Mark a request as completed (updates next execution time).
  void complete_request(uint16_t reg_addr, ClockMs now_ms);

  // Update a request's interval.
  void update_interval(uint16_t reg_addr, ClockMs new_interval_ms);

  // Number of active requests.
  size_t count() const { return count_; }

  // Clear all requests.
  void clear();

private:
  static constexpr size_t kMaxRequests = 32;

  struct RequestEntry {
    uint16_t reg_addr;
    Priority priority;
    ClockMs next_request_ms;
    ClockMs interval_ms;
  };

  std::array<RequestEntry, kMaxRequests> requests_;
  size_t count_ = 0;

  // Find request by address.
  RequestEntry* find(uint16_t reg_addr);
  const RequestEntry* find(uint16_t reg_addr) const;

  // Calculate next request time.
  ClockMs calculate_next_time(ClockMs now_ms, ClockMs interval_ms) const {
    return now_ms > 0 ? now_ms + interval_ms : interval_ms;
  }
};

inline bool Scheduler::add_request(uint16_t reg_addr, Priority priority, ClockMs interval_ms, ClockMs now_ms) {
  if (count_ >= kMaxRequests || find(reg_addr)) {
    return false;
  }
  ClockMs next_time = interval_ms;  // Default: first execution at interval_ms
  if (now_ms > 0) {
    next_time = now_ms + interval_ms;
  }
  requests_[count_++] = {reg_addr, priority, next_time, interval_ms};
  return true;
}

inline void Scheduler::remove_request(uint16_t reg_addr) {
  for (size_t i = 0; i < count_; ++i) {
    if (requests_[i].reg_addr == reg_addr) {
      // Shift remaining entries
      for (size_t j = i; j < count_ - 1; ++j) {
        requests_[j] = requests_[j + 1];
      }
      count_--;
      break;
    }
  }
}

inline bool Scheduler::get_next_request(ClockMs now_ms, uint16_t* reg_addr_out, Priority* priority_out) {
  // Find the highest priority request that is due
  uint16_t best_addr = 0;
  Priority best_priority = Priority::kLow;
  bool found = false;

  for (size_t i = 0; i < count_; ++i) {
    if (requests_[i].next_request_ms <= now_ms) {
      if (!found || requests_[i].priority < best_priority) {
        best_addr = requests_[i].reg_addr;
        best_priority = requests_[i].priority;
        found = true;
      }
    }
  }

  if (found) {
    *reg_addr_out = best_addr;
    *priority_out = best_priority;
    return true;
  }
  return false;
}

inline void Scheduler::complete_request(uint16_t reg_addr, ClockMs now_ms) {
  auto* req = find(reg_addr);
  if (req) {
    req->next_request_ms = now_ms + req->interval_ms;
  }
}

inline void Scheduler::update_interval(uint16_t reg_addr, ClockMs new_interval_ms) {
  auto* req = find(reg_addr);
  if (req) {
    req->interval_ms = new_interval_ms;
  }
}

inline void Scheduler::clear() {
  count_ = 0;
}

inline Scheduler::RequestEntry* Scheduler::find(uint16_t reg_addr) {
  for (size_t i = 0; i < count_; ++i) {
    if (requests_[i].reg_addr == reg_addr) {
      return &requests_[i];
    }
  }
  return nullptr;
}

inline const Scheduler::RequestEntry* Scheduler::find(uint16_t reg_addr) const {
  for (size_t i = 0; i < count_; ++i) {
    if (requests_[i].reg_addr == reg_addr) {
      return &requests_[i];
    }
  }
  return nullptr;
}

}  // namespace deye