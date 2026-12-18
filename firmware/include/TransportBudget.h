#pragma once
#include <stdint.h>

// Pure transport-layer budget helpers, no Arduino dependencies.
// Used by SolarmanV5Transport to split per-request timeout between V5 and raw fallback.
// total <= 1000 ms: all budget goes to V5. Otherwise 70% target, clamped to
// [min 2500, max total-1000]; the leave-1000-for-raw cap wins on conflict.
inline uint32_t v5BudgetMs(uint32_t totalTimeoutMs) {
  if (totalTimeoutMs <= 1000) return totalTimeoutMs;
  const uint32_t minV5 = 2500;
  const uint32_t maxV5 = totalTimeoutMs - 1000;
  if (minV5 >= maxV5) return maxV5;
  const uint32_t scaled = (totalTimeoutMs * 7) / 10;
  return (scaled < minV5) ? minV5 : (scaled > maxV5 ? maxV5 : scaled);
}

inline uint32_t rawBudgetMs(uint32_t totalTimeoutMs) {
  const uint32_t v5 = v5BudgetMs(totalTimeoutMs);
  return (totalTimeoutMs > v5) ? (totalTimeoutMs - v5) : 0;
}
