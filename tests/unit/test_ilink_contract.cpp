#include <gtest/gtest.h>
#include "ilink.h"
#include "link_factory.h"
#include <memory>

namespace deye {

// Mock implementation of ILink for testing
class MockLink : public ILink {
public:
  Result connect(ClockMs now, ClockMs deadline) override {
    connected_ = true;
    return Result::kOk;
  }
  
  void close() override {
    connected_ = false;
  }
  
  bool is_online() const override {
    return connected_;
  }
  
  Result read_holding_registers(uint16_t addr, uint16_t count, uint16_t* out, 
                               ClockMs now, ClockMs deadline) override {
    if (!connected_) return Result::kInvalidFrame;
    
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
    if (!connected_) return 0;
    
    size_t response_size = std::min(count * 2, buffer_size);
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

// Contract tests for ILink interface
class ILinkContractTest : public ::testing::Test {
protected:
  std::unique_ptr<MockLink> link_;
  
  void SetUp() override {
    link_ = std::make_unique<MockLink>();
  }
  
  void TearDown() override {
    link_.reset();
  }
};

// Test 1: Basic connectivity
TEST_F(ILinkContractTest, BasicConnectivity) {
  EXPECT_FALSE(link_->is_online());
  
  ClockMs now = 0;
  ClockMs deadline = 1000;
  auto result = link_->connect(now, deadline);
  
  EXPECT_EQ(result, Result::kOk);
  EXPECT_TRUE(link_->is_online());
}

// Test 2: Connection failure
TEST_F(ILinkContractTest, ConnectionFailure) {
  link_->set_connected(false);
  
  ClockMs now = 0;
  ClockMs deadline = 1000;
  auto result = link_->connect(now, deadline);
  
  EXPECT_EQ(result, Result::kInvalidFrame);
  EXPECT_FALSE(link_->is_online());
}

// Test 3: Basic read operation
TEST_F(ILinkContractTest, BasicReadOperation) {
  link_->set_connected(true);
  
  uint16_t values[10];
  ClockMs now = 0;
  ClockMs deadline = 1000;
  auto result = link_->read_holding_registers(0x1000, 5, values, now, deadline);
  
  EXPECT_EQ(result, Result::kOk);
  EXPECT_EQ(values[0], 0x1000);
  EXPECT_EQ(values[1], 0x1001);
  EXPECT_EQ(values[2], 0x1002);
  EXPECT_EQ(values[3], 0x1003);
  EXPECT_EQ(values[4], 0x1004);
}

// Test 4: Read operation when offline
TEST_F(ILinkContractTest, ReadWhenOffline) {
  link_->set_connected(false);
  
  uint16_t values[10];
  ClockMs now = 0;
  ClockMs deadline = 1000;
  auto result = link_->read_holding_registers(0x1000, 5, values, now, deadline);
  
  EXPECT_EQ(result, Result::kInvalidFrame);
}

// Test 5: Close operation
TEST_F(ILinkContractTest, CloseOperation) {
  link_->set_connected(true);
  EXPECT_TRUE(link_->is_online());
  
  link_->close();
  EXPECT_FALSE(link_->is_online());
}

// Test 6: Statistics tracking
TEST_F(ILinkContractTest, StatisticsTracking) {
  auto stats = link_->stats();
  EXPECT_EQ(stats.requests, 0);
  EXPECT_EQ(stats.replies_ok, 0);
  EXPECT_EQ(stats.timeouts, 0);
  EXPECT_EQ(stats.reconnects, 0);
  EXPECT_EQ(stats.stale_replies, 0);
  EXPECT_EQ(stats.bad_crc, 0);
  EXPECT_EQ(stats.short_replies, 0);
  EXPECT_EQ(stats.rtt_sum_ms, 0);
  EXPECT_EQ(stats.rtt_max_ms, 0);
  EXPECT_EQ(stats.rtt_count, 0);
}

// Test 7: Name consistency
TEST_F(ILinkContractTest, NameConsistency) {
  const char* name = link_->name();
  EXPECT_NE(name, nullptr);
  EXPECT_GT(strlen(name), 0);
}

// Test 8: Error message consistency
TEST_F(ILinkContractTest,ErrorMessageConsistency) {
  const char* error = link_->last_error();
  EXPECT_NE(error, nullptr);
}

// Test 9: Request operation
TEST_F(ILinkContractTest, RequestOperation) {
  link_->set_connected(true);
  
  uint8_t buffer[100];
  ClockMs deadline = 1000;
  auto size = link_->request(0x1000, 5, deadline, buffer, sizeof(buffer));
  
  EXPECT_GT(size, 0);
  EXPECT_LE(size, sizeof(buffer));
  
  // Verify the response format (should be Modbus-like)
  EXPECT_EQ(buffer[0], 0x10);  // Register high byte
  EXPECT_EQ(buffer[1], 0x00);  // Register low byte
}

// Test 10: Factory pattern
TEST_F(ILinkContractTest, FactoryPattern) {
  // Test that we can register and create links
  LinkFactory::register_link_type("mock", []() {
    return std::make_unique<MockLink>();
  });
  
  auto created_link = LinkFactory::create_link("mock");
  EXPECT_NE(created_link, nullptr);
  EXPECT_EQ(std::string(created_link->name()), "MockLink");
}

}  // namespace deye

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}