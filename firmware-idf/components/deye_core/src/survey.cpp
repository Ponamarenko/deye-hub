#include "survey.h"
#include <algorithm>
#include <numeric>

namespace deye {

SurveyManager::SurveyManager(ILink* link, Store* store, const SurveyConfig& config)
    : link_(link)
    , store_(store)
    , config_(config) {
  if (!link_) {
    fail_survey("Invalid link");
    return;
  }
  
  // Calculate total registers to survey
  progress_.total_registers = config_.end_addr - config_.start_addr + 1;
  progress_.total_batches = (progress_.total_registers + config_.batch_size - 1) / config_.batch_size;
}

SurveyManager::SurveyManager(ILink* link, const SurveyConfig& config)
    : link_(link)
    , store_(nullptr)
    , config_(config) {
  if (!link_) {
    fail_survey("Invalid link");
    return;
  }
  
  // Calculate total registers to survey
  progress_.total_registers = config_.end_addr - config_.start_addr + 1;
  progress_.total_batches = (progress_.total_registers + config_.batch_size - 1) / config_.batch_size;
}

SurveyManager::SurveyManager(ILink* link, const SurveyConfig& config)
    : link_(link)
    , store_(nullptr)
    , config_(config) {
  if (!link_) {
    fail_survey("Invalid link");
    return;
  }
  
  // Calculate total registers to survey
  progress_.total_registers = config_.end_addr - config_.start_addr + 1;
  progress_.total_batches = (progress_.total_registers + config_.batch_size - 1) / config_.batch_size;
}

bool SurveyManager::start() {
  if (progress_.state != SurveyState::kIdle && progress_.state != SurveyState::kPaused) {
    return false;
  }
  
  progress_.state = SurveyState::kRunning;
  progress_.start_time = get_current_time_ms();
  next_addr_ = config_.start_addr;
  retry_count_ = 0;
  last_batch_time_ = get_current_time_ms();
  
  progress_.results.clear();
  progress_.processed_registers = 0;
  progress_.successful_registers = 0;
  progress_.failed_registers = 0;
  progress_.current_batch = 0;
  
  update_progress();
  return true;
}

void SurveyManager::stop() {
  progress_.state = SurveyState::kStopped;
  update_progress();
}

void SurveyManager::pause() {
  if (progress_.state == SurveyState::kRunning) {
    progress_.state = SurveyState::kPaused;
    update_progress();
  }
}

void SurveyManager::resume() {
  if (progress_.state == SurveyState::kPaused) {
    progress_.state = SurveyState::kRunning;
    last_batch_time_ = get_current_time_ms();
    update_progress();
  }
}

void SurveyManager::update_config(const SurveyConfig& config) {
  config_ = config;
  progress_.total_registers = config_.end_addr - config_.start_addr + 1;
  progress_.total_batches = (progress_.total_registers + config_.batch_size - 1) / config_.batch_size;
  update_progress();
}

bool SurveyManager::can_start_batch() const {
  if (progress_.state != SurveyState::kRunning) return false;
  if (next_addr_ > config_.end_addr) return false;
  
  // Check batch interval
  ClockMs now = get_current_time_ms();
  if (now - last_batch_time_ < config_.batch_interval) return false;
  
  // Check retry timeout
  if (retry_count_ > 0 && now - last_batch_time_ < config_.timeout_ms) return false;
  
  return true;
}

bool SurveyManager::process_batch() {
  if (!can_start_batch()) return false;
  
  auto batch = get_next_batch();
  if (batch.empty()) return false;
  
  // Send request for this batch
  uint8_t buffer[256];
  size_t written = link_->request(
      batch[0], 
      static_cast<uint16_t>(batch.size()), 
      get_current_time_ms() + config_.timeout_ms,
      buffer, sizeof(buffer)
  );
  
  if (written == 0) {
    retry_count_++;
    if (retry_count_ >= config_.max_retries) {
      fail_survey("Max retries exceeded");
      return false;
    }
    return false;
  }
  
  // Process response (simplified - in real implementation would parse response)
  std::vector<uint16_t> values;
  for (size_t i = 0; i < batch.size() && i < written / 2; ++i) {
    values.push_back(batch[i]);  // Placeholder - should parse actual response
  }
  
  bool success = true;  // Placeholder - check response validity
  std::string error;
  
  handle_batch_result(values, success, error);
  return true;
}

void SurveyManager::handle_batch_result(const std::vector<uint16_t>& values, bool success, const std::string& error) {
  size_t batch_start = next_addr_;
  size_t batch_size = std::min(values.size(), static_cast<size_t>(config_.batch_size));
  
  for (size_t i = 0; i < batch_size; ++i) {
    uint16_t addr = batch_start + i;
    uint16_t value = i < values.size() ? values[i] : 0;
    
    SurveyResult result{
      .address = addr,
      .value = value,
      .timestamp = get_current_time_ms(),
      .success = success,
      .error = error
    };
    
    progress_.results.push_back(result);
    
    if (success) {
      progress_.successful_registers++;
      // Store successful result
      if (store_) {
        store_->set_register(addr, value);
      }
    } else {
      progress_.failed_registers++;
    }
    
    progress_.processed_registers++;
    
    // Call result callback
    if (result_callback_) {
      result_callback_(result);
    }
  }
  
  next_addr_ += batch_size;
  retry_count_ = 0;
  last_batch_time_ = get_current_time_ms();
  progress_.current_batch++;
  
  update_progress();
  
  // Check if survey is complete
  if (next_addr_ > config_.end_addr) {
    complete_survey();
  }
}

std::vector<uint16_t> SurveyManager::get_next_batch() {
  std::vector<uint16_t> batch;
  
  for (size_t i = 0; i < config_.batch_size && next_addr_ <= config_.end_addr; ++i) {
    batch.push_back(next_addr_++);
  }
  
  return batch;
}

void SurveyManager::update_progress() {
  progress_.last_update = get_current_time_ms();
  
  if (progress_callback_) {
    progress_callback_(progress_);
  }
}

void SurveyManager::complete_survey() {
  progress_.state = SurveyState::kCompleted;
  update_progress();
}

void SurveyManager::fail_survey(const std::string& error) {
  progress_.state = SurveyState::kFailed;
  progress_.error = error;
  update_progress();
}

}  // namespace deye