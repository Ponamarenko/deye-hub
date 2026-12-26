# Adding a New Transport Protocol

## Overview

This document describes how to add a new transport protocol to Deye Hub 3.0. The system uses the ILink interface to support different communication protocols while maintaining a consistent API.

## Architecture

The transport system consists of:

1. **ILink Interface**: Abstract base class defining the contract
2. **Concrete Implementations**: V5, Modbus RTU, Modbus TCP, etc.
3. **Link Factory**: Factory pattern for creating link instances
4. **Link Manager**: Manages connection state and retry logic

## ILink Interface

The ILink interface defines the following methods:

```cpp
class ILink {
public:
  virtual ~ILink() = default;

  // Connect (open stream + protocol handshake if needed)
  virtual Result connect(ClockMs now, ClockMs deadline) = 0;

  // Close the underlying stream
  virtual void close() = 0;

  // Is the link online?
  virtual bool is_online() const = 0;

  // Read `count` holding registers starting at `addr`
  virtual Result read_holding_registers(uint16_t addr, uint16_t count,
                                        uint16_t* out, ClockMs now,
                                        ClockMs deadline) = 0;

  // Link name for diagnostics
  virtual const char* name() const = 0;

  // Cumulative statistics
  virtual LinkStats stats() const = 0;

  // Last error text (valid after a failed call)
  virtual const char* last_error() const = 0;
};
```

## Step 1: Create Transport Class

Create a new class that implements the ILink interface:

```cpp
// Example: CustomTransport.h
#pragma once

#include "ilink.h"
#include "stream.h"
#include <memory>

namespace deye {

class CustomTransport : public ILink {
public:
  CustomTransport(const std::string& connection_string);
  ~CustomTransport() override;

  // ILink interface implementation
  Result connect(ClockMs now, ClockMs deadline) override;
  void close() override;
  bool is_online() const override;
  Result read_holding_registers(uint16_t addr, uint16_t count, uint16_t* out, 
                               ClockMs now, ClockMs deadline) override;
  const char* name() const override;
  LinkStats stats() const override;
  const char* last_error() const override;

private:
  std::unique_ptr<Stream> stream_;
  bool connected_;
  LinkStats stats_;
  std::string last_error_;
  
  // Custom protocol methods
  bool perform_handshake();
  Result send_request(uint16_t addr, uint16_t count);
  Result receive_response(uint16_t* out, size_t count);
};

}  // namespace deye
```

## Step 2: Implement Transport Class

```cpp
// Example: CustomTransport.cpp
#include "CustomTransport.h"
#include "esp_log.h"

static const char *TAG = "custom_transport";

namespace deye {

CustomTransport::CustomTransport(const std::string& connection_string)
    : connected_(false) {
  // Parse connection string and initialize stream
  // Example: "tcp://192.168.1.100:502"
  stream_ = std::make_unique<Stream>(connection_string);
}

CustomTransport::~CustomTransport() {
  close();
}

Result CustomTransport::connect(ClockMs now, ClockMs deadline) {
  if (connected_) {
    return Result::kOk;
  }

  // Connect the underlying stream
  auto result = stream_->connect(now, deadline);
  if (result != Result::kOk) {
    last_error_ = "Stream connection failed";
    return result;
  }

  // Perform protocol-specific handshake
  if (!perform_handshake()) {
    last_error_ = "Handshake failed";
    return Result::kInvalidFrame;
  }

  connected_ = true;
  stats_.reconnects++;
  return Result::kOk;
}

void CustomTransport::close() {
  if (connected_) {
    stream_->close();
    connected_ = false;
    stats_.reconnects++;
  }
}

bool CustomTransport::is_online() const {
  return connected_ && stream_->is_connected();
}

Result CustomTransport::read_holding_registers(uint16_t addr, uint16_t count, 
                                             uint16_t* out, ClockMs now, 
                                             ClockMs deadline) {
  if (!connected_) {
    return Result::kInvalidFrame;
  }

  // Send request
  auto result = send_request(addr, count);
  if (result != Result::kOk) {
    return result;
  }

  // Receive response
  return receive_response(out, count);
}

const char* CustomTransport::name() const {
  return "CustomTransport";
}

LinkStats CustomTransport::stats() const {
  return stats_;
}

const char* CustomTransport::last_error() const {
  return last_error_.c_str();
}

bool CustomTransport::perform_handshake() {
  // Implement protocol-specific handshake
  // Example: Send identification packet and receive response
  return true;
}

Result CustomTransport::send_request(uint16_t addr, uint16_t count) {
  // Implement protocol-specific request sending
  // Example: Build Modbus-like packet and send
  return Result::kOk;
}

Result CustomTransport::receive_response(uint16_t* out, size_t count) {
  // Implement protocol-specific response receiving
  // Example: Parse response and extract register values
  return Result::kOk;
}

}  // namespace deye
```

## Step 3: Register with Factory

Add your transport to the LinkFactory:

```cpp
// In link_factory.cpp
#include "CustomTransport.h"

std::unique_ptr<ILink> LinkFactory::create_custom_link(const std::string& connection_string) {
  return std::make_unique<CustomTransport>(connection_string);
}

// Register the transport type
void LinkFactory::register_custom_transport() {
  register_link_type("custom", []() {
    return std::make_unique<CustomTransport>("default://");
  });
}
```

## Step 4: Update CMakeLists.txt

Add your transport to the build system:

```cmake
# In components/custom_transport/CMakeLists.txt
idf_component_register(
    SRCS "CustomTransport.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_netif
)
```

## Step 5: Update Main Application

Update the main application to use your new transport:

```cpp
// In main.cpp
#include "link_factory.h"

void app_main() {
    // Create custom transport
    auto custom_link = LinkFactory::create_custom_link("tcp://192.168.1.100:502");
    
    // Use the link in your application
    // ...
}
```

## Step 6: Add Unit Tests

Create comprehensive unit tests for your transport:

```cpp
// In tests/unit/test_custom_transport.cpp
#include <gtest/gtest.h>
#include "CustomTransport.h"

namespace deye {

class CustomTransportTest : public ::testing::Test {
protected:
    std::unique_ptr<CustomTransport> transport_;
    
    void SetUp() override {
        transport_ = std::make_unique<CustomTransport>("tcp://127.0.0.1:502");
    }
};

TEST_F(CustomTransportTest, ConnectionTest) {
    auto result = transport_->connect(0, 1000);
    EXPECT_EQ(result, Result::kOk);
}

TEST_F(CustomTransportTest, ReadTest) {
    transport_->connect(0, 1000);
    
    uint16_t values[10];
    auto result = transport_->read_holding_registers(0x1000, 5, values, 0, 1000);
    EXPECT_EQ(result, Result::kOk);
}

}  // namespace deye
```

## Step 7: Update Documentation

Add your transport to the project documentation:

1. Update this guide with your specific protocol details
2. Add configuration options to `sdkconfig.defaults`
3. Document any special requirements or limitations

## Step 8: Integration Testing

Perform integration testing with the full system:

1. **Unit Tests**: Test individual transport methods
2. **Integration Tests**: Test with real hardware if available
3. **System Tests**: Test with the full Deye Hub application
4. **Performance Tests**: Measure latency and throughput

## Best Practices

1. **Error Handling**: Implement comprehensive error handling
2. **Logging**: Use ESP_LOG for debugging and monitoring
3. **Resource Management**: Properly manage memory and connections
4. **Thread Safety**: Ensure thread-safe operation
5. **Configuration**: Make transport configurable
6. **Documentation**: Document all public methods and configuration options

## Common Pitfalls

1. **Connection Management**: Properly handle connection failures and retries
2. **Buffer Management**: Avoid buffer overflows
3. **Timeout Handling**: Implement proper timeout mechanisms
4. **Resource Cleanup**: Ensure proper cleanup in destructor
5. **Thread Safety**: Be aware of thread safety implications

## Example: Adding Modbus TCP

Here's a complete example of adding Modbus TCP support:

```cpp
// ModbusTcpTransport.h
#pragma once

#include "ilink.h"
#include <memory>

namespace deye {

class ModbusTcpTransport : public ILink {
public:
  ModbusTcpTransport(const std::string& host, int port);
  ~ModbusTcpTransport() override;

  Result connect(ClockMs now, ClockMs deadline) override;
  void close() override;
  bool is_online() const override;
  Result read_holding_registers(uint16_t addr, uint16_t count, uint16_t* out, 
                               ClockMs now, ClockMs deadline) override;
  const char* name() const override;
  LinkStats stats() const override;
  const char* last_error() const override;

private:
  std::string host_;
  int port_;
  bool connected_;
  LinkStats stats_;
  std::string last_error_;
};

}  // namespace deye
```

```cpp
// ModbusTcpTransport.cpp
#include "ModbusTcpTransport.h"
#include "esp_log.h"
#include <cstring>

static const char *TAG = "modbus_tcp";

namespace deye {

ModbusTcpTransport::ModbusTcpTransport(const std::string& host, int port)
    : host_(host), port_(port), connected_(false) {
}

ModbusTcpTransport::~ModbusTcpTransport() {
  close();
}

Result ModbusTcpTransport::connect(ClockMs now, ClockMs deadline) {
  // Implement TCP connection
  connected_ = true;
  return Result::kOk;
}

// ... rest of implementation

}  // namespace deye
```

## Conclusion

Adding a new transport protocol to Deye Hub 3.0 involves implementing the ILink interface, registering with the factory, and updating the build system. Follow these steps to ensure proper integration and maintainability.

For additional help, refer to the existing implementations (V5, Modbus RTU) and consult the project maintainers.

---

*This document will be updated as the transport system evolves.*