#pragma once

#include "types.h"
#include <array>
#include <cstdint>

namespace deye {

// Ring buffer for inverter data storage.
//
// Stores the latest register values with timestamps. Uses a fixed-size
// buffer for efficiency. Old entries are overwritten.
template <size_t Capacity>
class RingBuffer {
public:
  static constexpr size_t kCapacity = Capacity;

  RingBuffer() = default;

  // Add a new register value with timestamp.
  void add(uint16_t reg_addr, uint16_t value, ClockMs timestamp);

  // Get the latest value for a register (returns false if not found).
  bool get_latest(uint16_t reg_addr, uint16_t* value_out, ClockMs* timestamp_out) const;

  // Get all values for a register (newest first).
  size_t get_all(uint16_t reg_addr, uint16_t* values_out, ClockMs* timestamps_out, size_t max_count) const;

  // Clear all data.
  void clear();

  // Current size (number of entries).
  size_t size() const { return size_; }

  // Is the buffer full?
  bool full() const { return size_ == kCapacity; }

private:
  struct Entry {
    uint16_t reg_addr;
    uint16_t value;
    ClockMs timestamp;
  };

  std::array<Entry, kCapacity> buffer_;
  size_t head_ = 0;      // Next write position
  size_t size_ = 0;      // Current number of entries
};

template <size_t Capacity>
void RingBuffer<Capacity>::add(uint16_t reg_addr, uint16_t value, ClockMs timestamp) {
  buffer_[head_] = {reg_addr, value, timestamp};
  head_ = (head_ + 1) % kCapacity;
  if (size_ < kCapacity) {
    size_++;
  }
}

template <size_t Capacity>
bool RingBuffer<Capacity>::get_latest(uint16_t reg_addr, uint16_t* value_out, ClockMs* timestamp_out) const {
  size_t latest_idx = head_;
  for (size_t i = 0; i < size_; ++i) {
    latest_idx = (head_ - 1 - i + kCapacity) % kCapacity;
    if (buffer_[latest_idx].reg_addr == reg_addr) {
      if (value_out) *value_out = buffer_[latest_idx].value;
      if (timestamp_out) *timestamp_out = buffer_[latest_idx].timestamp;
      return true;
    }
  }
  return false;
}

template <size_t Capacity>
size_t RingBuffer<Capacity>::get_all(uint16_t reg_addr, uint16_t* values_out, ClockMs* timestamps_out, size_t max_count) const {
  size_t count = 0;
  for (size_t i = 0; i < size_ && count < max_count; ++i) {
    size_t idx = (head_ - 1 - i + kCapacity) % kCapacity;
    if (buffer_[idx].reg_addr == reg_addr) {
      if (values_out) values_out[count] = buffer_[idx].value;
      if (timestamps_out) timestamps_out[count] = buffer_[idx].timestamp;
      count++;
    }
  }
  return count;
}

template <size_t Capacity>
void RingBuffer<Capacity>::clear() {
  size_ = 0;
  head_ = 0;
}

}  // namespace deye