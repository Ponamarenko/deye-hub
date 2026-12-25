#pragma once

#include <Arduino.h>

enum RegDataType { REG_U16, REG_I16, REG_U32, REG_U64, REG_ASCII, REG_BIT };
enum RegAccessType { REG_READ, REG_WRITE, REG_READ_WRITE };

struct RegDescriptor {
  uint16_t addr;
  const char* name;
  const char* appField;
  RegDataType type;
  float scale;
  const char* unit;
  RegAccessType access;
  uint16_t minVal;
  uint16_t maxVal;
  const char* category;
};

class RegisterMap {
public:
  static const RegDescriptor REGISTERS[];
  static constexpr size_t REGISTER_COUNT = 322;
  static const RegDescriptor* find(uint16_t addr);
  static const RegDescriptor* findByName(const char* name);
};

