#pragma once

#include "ilink.h"
#include "v5.h"
#include "modbus.h"
#include <memory>

namespace deye {

// Factory for creating different types of links
class LinkFactory {
public:
  // Create a V5 link
  static std::unique_ptr<ILink> create_v5_link(const std::string& host, int port);
  
  // Create a Modbus RTU link
  static std::unique_ptr<ILink> create_modbus_rtu_link(const std::string& device, int baud_rate);
  
  // Create a Modbus TCP link
  static std::unique_ptr<ILink> create_modbus_tcp_link(const std::string& host, int port);
  
  // Register a custom link type
  using LinkCreator = std::function<std::unique_ptr<ILink>()>;
  static void register_link_type(const std::string& type, LinkCreator creator);
  
  // Create a link by type
  static std::unique_ptr<ILink> create_link(const std::string& type);
  
private:
  static std::map<std::string, LinkCreator> link_creators_;
};

}  // namespace deye