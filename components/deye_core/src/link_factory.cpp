#include "link_factory.h"
#include "v5.h"
#include "modbus.h"
#include <map>

namespace deye {

std::map<std::string, LinkFactory::LinkCreator> LinkFactory::link_creators_;

std::unique_ptr<ILink> LinkFactory::create_v5_link(const std::string& host, int port) {
  // TODO: Implement V5 link creation
  // This would create a V5Link that implements ILink interface
  return nullptr;
}

std::unique_ptr<ILink> LinkFactory::create_modbus_rtu_link(const std::string& device, int baud_rate) {
  // TODO: Implement Modbus RTU link creation
  // This would create a ModbusRtuLink that implements ILink interface
  return nullptr;
}

std::unique_ptr<ILink> LinkFactory::create_modbus_tcp_link(const std::string& host, int port) {
  // TODO: Implement Modbus TCP link creation
  // This would create a ModbusTcpLink that implements ILink interface
  return nullptr;
}

void LinkFactory::register_link_type(const std::string& type, LinkCreator creator) {
  link_creators_[type] = creator;
}

std::unique_ptr<ILink> LinkFactory::create_link(const std::string& type) {
  auto it = link_creators_.find(type);
  if (it != link_creators_.end()) {
    return it->second();
  }
  return nullptr;
}

}  // namespace deye