#pragma once
#include <stddef.h>

namespace tls_admission {
// Conservative initial guard; owner measurements may justify tuning this value.
static const size_t kMinimumLargestBlockBytes = 48U * 1024U;
inline bool canStart(size_t largestFreeBlockBytes) {
  return largestFreeBlockBytes >= kMinimumLargestBlockBytes;
}
}
