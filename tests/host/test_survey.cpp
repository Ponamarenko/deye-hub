#include "survey.h"
#include "ilink.h"
#include "store.h"
#include "types.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <map>

using namespace deye;

// Mock ILink for testing
class MockLink : public ILink {
public:
  Result connect(ClockMs now, ClockMs deadline) override {
    (void)now;
    (void)deadline;
    return connected_ ? Result::kOk : Result::kInvalidFrame;
  }
  
  void close() override {
    connected_ = false;
  }
  
  bool is_online() const override {
    return connected_;
  }
  
  Result read_holding_registers(uint16_t addr, uint16_t count, uint16_t* out, 
                               ClockMs now, ClockMs deadline) override {
    (void)now;
    (void)deadline;
    if (!connected_) return Result::kInvalidFrame;
    
    // Simulate response with mock data
    for (size_t i = 0; i < count; ++i) {
      out[i] = addr + i;
    }
    return Result::kOk;
  }
  
  const char* name() const override {
    return "MockLink";
  }
  
  LinkStats stats() const override {
    LinkStats stats;
    stats.requests = 1;
    stats.replies_ok = 1;
    return stats;
  }
  
  const char* last_error() const override {
    return "";
  }
  
  size_t request(uint16_t start_addr, uint16_t count, ClockMs deadline, uint8_t* buffer, size_t buffer_size) override {
    (void)deadline;
    if (!connected_) return 0;
    
    // Simulate response with mock data
    size_t response_size = std::min(static_cast<size_t>(count * 2), buffer_size);
    for (size_t i = 0; i < response_size / 2; ++i) {
      buffer[i * 2] = (start_addr + i) >> 8;
      buffer[i * 2 + 1] = (start_addr + i) & 0xFF;
    }
    return response_size;
  }
  
  void set_connected(bool connected) { connected_ = connected; }
  
private:
  bool connected_ = true;
};

// Mock Store for testing
class MockStore {
public:
  void set_register(uint16_t address, uint16_t value) {
    registers_[address] = value;
  }
  
  uint16_t get_register(uint16_t address) const {
    auto it = registers_.find(address);
    return it != registers_.end() ? it->second : 0;
  }
  
  void add(uint16_t address, uint16_t value) {
    registers_[address] = value;
  }
  
  uint16_t get_latest(uint16_t address) const {
    auto it = registers_.find(address);
    return it != registers_.end() ? it->second : 0;
  }
  
  std::vector<uint16_t> get_all(uint16_t address) const {
    std::vector<uint16_t> result;
    auto it = registers_.find(address);
    if (it != registers_.end()) {
      result.push_back(it->second);
    }
    return result;
  }
  
  void clear() {
    registers_.clear();
  }
  
private:
  std::map<uint16_t, uint16_t> registers_;
};

static int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d: %s\\n", __FILE__, __LINE__, #cond);              \
      failures++;                                                         \
    }                                                                     \
  } while (0)

static void test_survey_basic() {
  MockLink link;
  MockStore store;
  SurveyConfig config{
    .start_addr = 0x0000,
    .end_addr = 0x000F,
    .batch_size = 4,
    .batch_interval = 100,
    .max_retries = 2,
    .timeout_ms = 1000
  };
  
  SurveyManager survey(&link, config);
  
  CHECK(survey.get_progress().state == SurveyState::kIdle);
  CHECK(survey.get_progress().total_registers == 16);
  CHECK(survey.get_progress().total_batches == 4);
  
  // Start survey
  CHECK(survey.start());
  CHECK(survey.get_progress().state == SurveyState::kRunning);
  
  // Process a batch
  CHECK(survey.process_batch_test());
  
  // Check progress
  auto progress = survey.get_progress();
  CHECK(progress.processed_registers == 4);
  CHECK(progress.successful_registers == 4);
  CHECK(progress.current_batch == 1);
  CHECK(progress.results.size() == 4);
}

static void test_survey_completion() {
  MockLink link;
  MockStore store;
  SurveyConfig config{
    .start_addr = 0x0000,
    .end_addr = 0x0003,
    .batch_size = 2,
    .batch_interval = 50,
    .max_retries = 1,
    .timeout_ms = 500
  };
  
  SurveyManager survey(&link, config);
  
  // Start and complete survey
  CHECK(survey.start());
  
  // Process all batches
  CHECK(survey.process_batch_test());  // Batch 1: 0x0000-0x0001
  CHECK(survey.process_batch_test());  // Batch 2: 0x0002-0x0003
  
  // Survey should be complete
  CHECK(survey.get_progress().state == SurveyState::kCompleted);
  CHECK(survey.get_progress().processed_registers == 4);
  CHECK(survey.get_progress().successful_registers == 4);
  CHECK(survey.get_progress().progress() == 1.0);
}

static void test_survey_retry() {
  MockLink link;
  MockStore store;
  SurveyConfig config{
    .start_addr = 0x0000,
    .end_addr = 0x0003,
    .batch_size = 2,
    .batch_interval = 100,
    .max_retries = 2,
    .timeout_ms = 200
  };
  
  SurveyManager survey(&link, config);
  
  // Start survey
  CHECK(survey.start());
  
  // Simulate failure by disconnecting link
  link.set_connected(false);
  
  // First attempt should fail
  CHECK(!survey.process_batch_test());
  
  // Retry count should be incremented
  CHECK(survey.get_progress().failed_registers == 2);
  
  // Restore connection and retry
  link.set_connected(true);
  CHECK(survey.process_batch_test());
  
  // Survey should complete successfully
  CHECK(survey.get_progress().state == SurveyState::kCompleted);
  CHECK(survey.get_progress().successful_registers == 4);
}

static void test_survey_pause_resume() {
  MockLink link;
  MockStore store;
  SurveyConfig config{
    .start_addr = 0x0000,
    .end_addr = 0x0007,
    .batch_size = 2,
    .batch_interval = 50,
    .max_retries = 1,
    .timeout_ms = 500
  };
  
  SurveyManager survey(&link, config);
  
  // Start survey
  CHECK(survey.start());
  CHECK(survey.get_progress().state == SurveyState::kRunning);
  
  // Process one batch
  CHECK(survey.process_batch_test());
  
  // Pause survey
  survey.pause();
  CHECK(survey.get_progress().state == SurveyState::kPaused);
  
  // Should not process while paused
  CHECK(!survey.process_batch_test());
  
  // Resume survey
  survey.resume();
  CHECK(survey.get_progress().state == SurveyState::kRunning);
  
  // Process remaining batches
  CHECK(survey.process_batch_test());
  CHECK(survey.process_batch_test());
  CHECK(survey.process_batch_test());
  CHECK(survey.process_batch_test());
  
  // Survey should be complete
  CHECK(survey.get_progress().state == SurveyState::kCompleted);
}

static void test_survey_callbacks() {
  MockLink link;
  MockStore store;
  SurveyConfig config{
    .start_addr = 0x0000,
    .end_addr = 0x0003,
    .batch_size = 2,
    .batch_interval = 50,
    .max_retries = 1,
    .timeout_ms = 500
  };
  
  SurveyManager survey(&link, config);
  
  bool progress_called = false;
  bool result_called = false;
  
  survey.set_progress_callback([&progress_called](const SurveyProgress& progress) {
    progress_called = true;
    CHECK(progress.state == SurveyState::kRunning);
  });
  
  survey.set_result_callback([&result_called](const SurveyResult& result) {
    result_called = true;
    CHECK(result.success == true);
    CHECK(result.address >= 0x0000);
  });
  
  // Start survey and process
  CHECK(survey.start());
  CHECK(survey.process_batch_test());
  
  // Check callbacks were called
  CHECK(progress_called);
  CHECK(result_called);
}

static void test_survey_config_update() {
  MockLink link;
  MockStore store;
  
  SurveyConfig initial_config{
    .start_addr = 0x0000,
    .end_addr = 0x000F,
    .batch_size = 4,
    .batch_interval = 100
  };
  
  SurveyManager survey(&link, &store, initial_config);
  CHECK(survey.get_progress().total_registers == 16);
  
  // Update config
  SurveyConfig new_config{
    .start_addr = 0x0010,
    .end_addr = 0x001F,
    .batch_size = 2,
    .batch_interval = 50
  };
  
  survey.update_config(new_config);
  CHECK(survey.get_progress().total_registers == 16);
  CHECK(survey.get_config().start_addr == 0x0010);
  CHECK(survey.get_config().end_addr == 0x001F);
}

int main() {
  test_survey_basic();
  test_survey_completion();
  test_survey_retry();
  test_survey_pause_resume();
  test_survey_callbacks();
  test_survey_config_update();

  if (failures == 0) {
    printf("test_survey: all checks passed\\n");
    return 0;
  }
  printf("test_survey: %d failure(s)\\n", failures);
  return 1;
}