#pragma once

#include "ilink.h"
#include "types.h"
#include <vector>
#include <cstdint>
#include <string>
#include <functional>

namespace deye {

// Forward declaration
class Store;

// Survey result for a register
struct SurveyResult {
  uint16_t address;
  uint16_t value;
  ClockMs timestamp;
  bool success;
  std::string error;
  
  SurveyResult() : address(0), value(0), timestamp(0), success(false) {}
};

// Survey session configuration
struct SurveyConfig {
  uint16_t start_addr = 0x0000;
  uint16_t end_addr = 0xFFFF;
  uint16_t batch_size = 10;  // Registers per request
  ClockMs batch_interval = 1000;  // ms between batches
  uint8_t max_retries = 3;
  ClockMs timeout_ms = 5000;
  bool allow_unknown = false;  // Allow unknown addresses
};

// Survey state machine
enum class SurveyState {
  kIdle,
  kRunning,
  kPaused,
  kCompleted,
  kFailed,
  kStopped
};

// Survey progress tracking
struct SurveyProgress {
  SurveyState state = SurveyState::kIdle;
  uint16_t total_registers = 0;
  uint16_t processed_registers = 0;
  uint16_t successful_registers = 0;
  uint16_t failed_registers = 0;
  uint16_t current_batch = 0;
  uint16_t total_batches = 0;
  ClockMs start_time = 0;
  ClockMs last_update = 0;
  std::string error;
  std::vector<SurveyResult> results;
  
  double progress() const {
    if (total_registers == 0) return 0.0;
    return static_cast<double>(processed_registers) / total_registers;
  }
  
  bool is_complete() const {
    return state == SurveyState::kCompleted || state == SurveyState::kFailed;
  }
};

// Survey manager for register discovery
class SurveyManager {
public:
  SurveyManager(ILink* link, Store* store, const SurveyConfig& config);
  SurveyManager(ILink* link, const SurveyConfig& config);
  
  // Control interface
  bool start();
  void stop();
  void pause();
  void resume();
  
  
  
  // Progress and results
  const SurveyProgress& get_progress() const { return progress_; }
  const std::vector<SurveyResult>& get_results() const { return progress_.results; }
  
  // Test methods (for unit testing)
  bool can_start_batch_test() { return can_start_batch(); }
  bool process_batch_test() { return process_batch(); }
  
  // Configuration
  void update_config(const SurveyConfig& config);
  const SurveyConfig& get_config() const { return config_; }
  
  // Callback interface
  using ProgressCallback = std::function<void(const SurveyProgress&)>;
  using ResultCallback = std::function<void(const SurveyResult&)>;
  
  void set_progress_callback(ProgressCallback callback) { progress_callback_ = callback; }
  void set_result_callback(ResultCallback callback) { result_callback_ = callback; }

private:
  ILink* link_;
  Store* store_;
  SurveyConfig config_;
  SurveyProgress progress_;
  
  ProgressCallback progress_callback_;
  ResultCallback result_callback_;
  
  // Internal state
  uint16_t next_addr_ = 0;
  uint8_t retry_count_ = 0;
  ClockMs last_batch_time_ = 0;
  
  // Survey logic
  bool can_start_batch() const;
  bool process_batch();
  void handle_batch_result(const std::vector<uint16_t>& values, bool success, const std::string& error);
  void update_progress();
  void complete_survey();
  void fail_survey(const std::string& error);
  
  // Batch management
  std::vector<uint16_t> get_next_batch();
  void mark_batch_completed();
};

}  // namespace deye