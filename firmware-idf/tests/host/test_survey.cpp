#include "survey.h"
#include "ilink.h"
#include "store.h"
#include <cstdio>
#include <cstring>
#include <vector>

using namespace deye;

// Mock ILink for testing
class MockLink : public ILink {
public:
  bool connect() override { return connected_; }
  void disconnect() override { connected_ = false; }
  size_t request(uint16_t start_addr, uint16_t count, ClockMs deadline, uint8_t* buffer, size_t buffer_size) override {
    if (!connected_) return 0;
    
    // Simulate response with mock data
    size_t response_size = std::min(count * 2, buffer_size);
    for (size_t i = 0; i < response_size / 2; ++i) {
      buffer[i * 2] = (start_addr + i) >> 8;
      buffer[i * 2 + 1] = (start_addr + i) & 0xFF;
    }
    return response_size;
  }
  LinkState state() const override { return state_; }
  void set_state(LinkState s) { state_ = s; }
  
  void set_connected(bool connected) { connected_ = connected; }
  
private:
  bool connected_ = true;
  LinkState state_ = LinkState::kOnline;
};

// Mock Store for testing
class MockStore : public Store {
public:
  void set_register(uint16_t address, uint16_t value) override {
    registers_[address] = value;
  }
  
  uint16_t get_register(uint16_t address) const override {
    auto it = registers_.find(address);
    return it != registers_.end() ? it->second : 0;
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
  
  SurveyManager survey(&link, &store, config);
  
  CHECK(survey.get_progress().state == SurveyState::kIdle);
  CHECK(survey.get_progress().total_registers == 16);
  CHECK(survey.get_progress().total_batches == 4);
  
  // Start survey
  CHECK(survey.start());
  CHECK(survey.get_progress().state == SurveyState::kRunning);
  
  // Process a batch
  CHECK(survey.process_batch());
  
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
  
  SurveyManager survey(&link, &store, config);
  
  // Start and complete survey
  CHECK(survey.start());
  
  // Process all batches
  CHECK(survey.process_batch());  // Batch 1: 0x0000-0x0001
  CHECK(survey.process_batch());  // Batch 2: 0x0002-0x0003
  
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
  
  SurveyManager survey(&link, &store, config);
  
  // Start survey
  CHECK(survey.start());
  
  // Simulate failure by disconnecting link
  link.set_connected(false);
  
  // First attempt should fail
  CHECK(!survey.process_batch());
  
  // Retry count should be incremented
  CHECK(survey.get_progress().failed_registers == 2);
  
  // Restore connection and retry
  link.set_connected(true);
  CHECK(survey.process_batch());
  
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
  
  SurveyManager survey(&link, &store, config);
  
  // Start survey
  CHECK(survey.start());
  CHECK(survey.get_progress().state == SurveyState::kRunning);
  
  // Process one batch
  CHECK(survey.process_batch());
  
  // Pause survey
  survey.pause();
  CHECK(survey.get_progress().state == SurveyState::kPaused);
  
  // Should not process while paused
  CHECK(!survey.process_batch());
  
  // Resume survey
  survey.resume();
  CHECK(survey.get_progress().state == SurveyState::kRunning);
  
  // Process remaining batches
  CHECK(survey.process_batch());
  CHECK(survey.process_batch());
  CHECK(survey.process_batch());
  CHECK(survey.process_batch());
  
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
  
  SurveyManager survey(&link, &store, config);
  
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
  CHECK(survey.process_batch());
  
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