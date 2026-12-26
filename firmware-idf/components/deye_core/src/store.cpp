#include "store.h"

namespace deye {

void Store::set_register(uint16_t address, uint16_t value) {
  RegisterData data;
  data.value = value;
  data.timestamp = 0;  // TODO: Implement proper time source
  data.quality = 1;  // Valid
  registers_[address] = data;
}

void Store::add(uint16_t address, uint16_t value) {
  RegisterData data;
  data.value = value;
  data.timestamp = 0;  // TODO: Implement proper time source
  data.quality = 1;  // Valid
  registers_[address] = data;
}

uint16_t Store::get_register(uint16_t address) const {
  auto it = registers_.find(address);
  return it != registers_.end() ? it->second.value : 0;
}

bool Store::get_latest(uint16_t address, RegisterData* data_out) const {
  auto it = registers_.find(address);
  if (it != registers_.end() && data_out) {
    *data_out = it->second;
    return true;
  }
  return false;
}

std::vector<RegisterData> Store::get_all(uint16_t address) const {
  std::vector<RegisterData> result;
  auto it = registers_.find(address);
  if (it != registers_.end()) {
    result.push_back(it->second);
  }
  return result;
}

std::map<uint16_t, RegisterData> Store::create_snapshot() const {
  return registers_;
}

void Store::update_quality(const std::vector<uint16_t>& addresses, uint8_t quality) {
  for (uint16_t address : addresses) {
    auto it = registers_.find(address);
    if (it != registers_.end()) {
      it->second.quality = quality;
    }
  }
}

void Store::clear() {
  registers_.clear();
}

size_t Store::size() const {
  return registers_.size();
}

bool Store::has_register(uint16_t address) const {
  return registers_.find(address) != registers_.end();
}

}  // namespace deye