#pragma once

#include "types.h"
#include <map>
#include <vector>
#include <cstdint>

namespace deye {

// Register data with timestamp and quality
struct RegisterData {
  uint16_t value;
  ClockMs timestamp;
  uint8_t quality;  // 0 = unknown, 1 = valid, 2 = stale, 3 = invalid
};

// Store for register snapshots (address -> data)
//
// Stores the latest register values with timestamps and quality indicators.
// Provides snapshot functionality for consistent data access.
class Store {
public:
  Store() = default;

  // Add or update a register value
  void set_register(uint16_t address, uint16_t value);
  
  // Add a register value with timestamp
  void add(uint16_t address, uint16_t value);
  
  // Get the latest value for a register
  uint16_t get_register(uint16_t address) const;
  
  // Get the latest value with timestamp and quality
  bool get_latest(uint16_t address, RegisterData* data_out) const;
  
  // Get all values for a register (newest first)
  std::vector<RegisterData> get_all(uint16_t address) const;
  
  // Create a snapshot of current register state
  std::map<uint16_t, RegisterData> create_snapshot() const;
  
  // Update quality for multiple registers
  void update_quality(const std::vector<uint16_t>& addresses, uint8_t quality);
  
  // Clear all data
  void clear();
  
  // Get register count
  size_t size() const;
  
  // Check if register exists
  bool has_register(uint16_t address) const;

private:
  std::map<uint16_t, RegisterData> registers_;
};

}  // namespace deye