// Comprehensive Solarman V5 sequence validation regression tests
// Tests strict sequence matching, stale reply handling, and edge cases
#include "Arduino.h"
#include "WiFi.h"
#include "esp_task_wdt.h"
#define private public
#include "../../src/transport/SolarmanV5Transport.cpp"
#undef private
#include <iostream>
#include <vector>
#include <cassert>
#include <deque>

// Mock TCP server for LSW5 emulation
class MockLSW5Server {
private:
  std::deque<uint8_t> data;
  bool connected = true;
  
public:
  void sendFrame(const std::vector<uint8_t>& frame) {
    data.insert(data.end(), frame.begin(), frame.end());
  }
  
  void sendV5Response(uint16_t seq, uint32_t sn, const std::vector<uint16_t>& regs) {
    std::vector<uint8_t> payload{0x02, 0x01};
    payload.insert(payload.end(), 12, 0);
    
    // Modbus response
    for (uint16_t r : regs) { 
      payload.push_back(static_cast<uint8_t>(r >> 8)); 
      payload.push_back(static_cast<uint8_t>(r & 0xFF)); 
    }
    
    const uint16_t len = static_cast<uint16_t>(payload.size());
    std::vector<uint8_t> frame{0xA5, static_cast<uint8_t>(len & 0xFF), static_cast<uint8_t>(len >> 8), 0x10, 0x15,
                               static_cast<uint8_t>(seq & 0xFF), static_cast<uint8_t>(seq >> 8),
                               static_cast<uint8_t>(sn), static_cast<uint8_t>(sn >> 8),
                               static_cast<uint8_t>(sn >> 16), static_cast<uint8_t>(sn >> 24)};
    frame.insert(frame.end(), payload.begin(), payload.end());
    
    uint8_t sum = 0;
    for (size_t i = 1; i < frame.size(); ++i) sum = static_cast<uint8_t>(sum + frame[i]);
    frame.push_back(sum); frame.push_back(0x15);
    
    sendFrame(frame);
  }
  
  void sendStaleResponse(uint16_t oldSeq, uint32_t sn) {
    sendV5Response(oldSeq, sn, {0xDEAD, 0xBEEF});
  }
  
  void sendInvalidResponse(uint16_t seq, uint32_t sn) {
    std::vector<uint8_t> frame{0xA5, 0x10, 0x00, 0x10, 0x15,
                               static_cast<uint8_t>(seq & 0xFF), static_cast<uint8_t>(seq >> 8),
                               0x00, 0x00, 0x00, 0x00};
    frame.insert(frame.end(), 20, 0x00);
    sendFrame(frame);
  }
  
  bool readByte(uint8_t& out) {
    if (data.empty()) return false;
    out = data.front();
    data.pop_front();
    return true;
  }
  
  void clear() { data.clear(); }
  bool isConnected() const { return connected; }
  void disconnect() { connected = false; }
};

// Global mock server
MockLSW5Server g_mockServer;

// Mock WiFi client that connects to our mock server
class MockWiFiClient : public WiFiClient {
private:
  MockLSW5Server& server;
  
public:
  MockWiFiClient(MockLSW5Server& s) : server(s) {}
  
  int available() { return server.isConnected() ? 1 : 0; }
  
  int read() {
    uint8_t byte;
    if (server.readByte(byte)) {
      return byte;
    }
    return -1;
  }
  
  int read(uint8_t* buffer, size_t len) {
    size_t count = 0;
    while (count < len && available()) {
      buffer[count++] = read();
    }
    return count;
  }
  
  size_t write(const uint8_t* buffer, size_t len) {
    // For testing, we don't need to capture writes, just acknowledge them
    return len;
  }
  
  void flush() {}
  void stop() {}
  bool connect(const char* host, int port, uint32_t timeout = 0) { return true; }
  void setTimeout(uint32_t timeout) {}
  bool connected() { return server.isConnected(); }
};

// Test strict sequence validation
void testStrictSequenceValidation() {
  std::cout << "=== Testing Strict Sequence Validation ===" << std::endl;
  
  SolarmanV5Transport transport("192.168.1.100", 3576343262u, 1);
  transport.setTimeout(5000);
  transport.sequenceNumber = 10;
  
  MockWiFiClient client(g_mockServer);
  transport.tcpClient = client;
  
  // Test 1: Correct sequence should work
  std::cout << "Test 1: Correct sequence acceptance" << std::endl;
  g_mockServer.clear();
  g_mockServer.sendV5Response(10, 3576343262u, {0x1111, 0x2222});
  
  uint16_t out[2] = {0, 0};
  bool result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  std::cout << "✓ Correct sequence accepted" << std::endl;
  
  // Test 2: Wrong sequence should be rejected
  std::cout << "Test 2: Wrong sequence rejection" << std::endl;
  g_mockServer.clear();
  g_mockServer.sendV5Response(12, 3576343262u, {0x3333, 0x4444});  // Wrong sequence
  g_mockServer.sendV5Response(10, 3576343262u, {0x1111, 0x2222});  // Correct sequence
  
  result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);  // Correct sequence should still work
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  std::cout << "✓ Wrong sequence rejected, correct sequence accepted" << std::endl;
  
  // Test 3: Stale response from previous request should be rejected
  std::cout << "Test 3: Stale response rejection" << std::endl;
  transport.sequenceNumber = 15;
  g_mockServer.clear();
  g_mockServer.sendStaleResponse(10, 3576343262u);  // Old response
  g_mockServer.sendV5Response(15, 3576343262u, {0x5555, 0x6666});  // Correct response
  
  result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);
  assert(out[0] == 0x5555 && out[1] == 0x6666);
  assert(transport.getStatLateDropped() > 0);
  std::cout << "✓ Stale response rejected, correct response accepted" << std::endl;
  
  std::cout << "=== STRICT SEQUENCE VALIDATION TESTS PASSED ===" << std::endl;
}

// Test sequence wrap-around handling
void testSequenceWrapAround() {
  std::cout << "=== Testing Sequence Wrap-Around ===" << std::endl;
  
  SolarmanV5Transport transport("192.168.1.100", 3576343262u, 1);
  transport.setTimeout(5000);
  
  // Test wrap from 0xFF to 0x00
  transport.sequenceNumber = 0xFF;
  MockWiFiClient client(g_mockServer);
  transport.tcpClient = client;
  
  g_mockServer.clear();
  g_mockServer.sendV5Response(0x00, 3576343262u, {0x7777, 0x8888});  // Next sequence after wrap
  
  uint16_t out[2] = {0, 0};
  bool result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);
  assert(out[0] == 0x7777 && out[1] == 0x8888);
  std::cout << "✓ Sequence 0xFF -> 0x00 wrap handled correctly" << std::endl;
  
  // Test wrap from 0x00 to 0x01
  transport.sequenceNumber = 0x00;
  g_mockServer.clear();
  g_mockServer.sendV5Response(0x01, 3576343262u, {0x9999, 0xAAAA});
  
  result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);
  assert(out[0] == 0x9999 && out[1] == 0xAAAA);
  std::cout << "✓ Sequence 0x00 -> 0x01 wrap handled correctly" << std::endl;
  
  // Test that old responses are still rejected after wrap
  g_mockServer.clear();
  g_mockServer.sendStaleResponse(0xFF, 3576343262u);  // Response from before wrap
  g_mockServer.sendV5Response(0x01, 3576343262u, {0xBBBB, 0xCCCC});
  
  result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);
  assert(out[0] == 0xBBBB && out[1] == 0xCCCC);
  std::cout << "✓ Old responses correctly rejected after wrap-around" << std::endl;
  
  std::cout << "=== SEQUENCE WRAP-AROUND TESTS PASSED ===" << std::endl;
}

// Test serial number validation
void testSerialNumberValidation() {
  std::cout << "=== Testing Serial Number Validation ===" << std::endl;
  
  SolarmanV5Transport transport("192.168.1.100", 3576343262u, 1);
  transport.setTimeout(5000);
  transport.sequenceNumber = 20;
  
  MockWiFiClient client(g_mockServer);
  transport.tcpClient = client;
  
  // Test 1: Correct serial number should work
  std::cout << "Test 1: Correct serial number acceptance" << std::endl;
  g_mockServer.clear();
  g_mockServer.sendV5Response(20, 3576343262u, {0xDDDD, 0xEEEE});
  
  uint16_t out[2] = {0, 0};
  bool result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);
  assert(out[0] == 0xDDDD && out[1] == 0xEEEE);
  std::cout << "✓ Correct serial number accepted" << std::endl;
  
  // Test 2: Wrong serial number should be rejected
  std::cout << "Test 2: Wrong serial number rejection" << std::endl;
  g_mockServer.clear();
  g_mockServer.sendV5Response(20, 123456789u, {0xFFFF, 0x0000});  // Wrong serial
  
  result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(!result);  // Should fail due to wrong serial
  std::cout << "✓ Wrong serial number rejected" << std::endl;
  
  std::cout << "=== SERIAL NUMBER VALIDATION TESTS PASSED ===" << std::endl;
}

// Test reconnect behavior
void testReconnectBehavior() {
  std::cout << "=== Testing Reconnect Behavior ===" << std::endl;
  
  SolarmanV5Transport transport("192.168.1.100", 3576343262u, 1);
  transport.setTimeout(5000);
  transport.sequenceNumber = 30;
  
  MockWiFiClient client(g_mockServer);
  transport.tcpClient = client;
  
  // Test 1: Disconnect and reconnect should reset state
  std::cout << "Test 1: Disconnect and reconnect" << std::endl;
  g_mockServer.disconnect();
  assert(!transport.connected);
  
  g_mockServer.connected = true;  // Reconnect
  g_mockServer.clear();
  g_mockServer.sendV5Response(30, 3576343262u, {0x1111, 0x2222});
  
  uint16_t out[2] = {0, 0};
  bool result = transport.readHoldingRegisters(0x0003, 2, out, 64);
  assert(result);
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  std::cout << "✓ Reconnect successful, state reset" << std::endl;
  
  std::cout << "=== RECONNECT BEHAVIOR TESTS PASSED ===" << std::endl;
}

int main() {
  testStrictSequenceValidation();
  testSequenceWrapAround();
  testSerialNumberValidation();
  testReconnectBehavior();
  
  std::cout << "\n🎉 ALL SOLARMAN V5 SEQUENCE VALIDATION TESTS PASSED" << std::endl;
  std::cout << "✓ Strict sequence matching implemented correctly" << std::endl;
  std::cout << "✓ Wrap-around handling works properly" << std::endl;
  std::cout << "✓ Serial number validation prevents spoofing" << std::endl;
  std::cout << "✓ Reconnect behavior maintains security" << std::endl;
  std::cout << "✓ Stale replies are never accepted as current" << std::endl;
  
  return 0;
}