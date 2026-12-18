#pragma once

// Pure transport-layer budget helpers, no Arduino dependencies.
// Used by SolarmanV5Transport to split per-request timeout between V5 and raw fallback.

inline uint32_t v5BudgetMs(uint32_t totalTimeoutMs) {
  if (totalTimeoutMs <= 1000) return totalTimeoutMs;  // весь бюджет V5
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

// Unit-test harness for host tests (no Arduino).
#ifdef TRANSPORT_BUDGET_TEST
#include <cstdio>
#include <cassert>
static void testTransportBudget() {
  // timeout=500: v5Budget=0 (no V5 time)
  assert(v5BudgetMs(500) == 0);
  assert(rawBudgetMs(500) == 500);

  // timeout=2500: minV5=2500, maxV5=1500 -> min>=max => v5=1500
  assert(v5BudgetMs(2500) == 1500);
  assert(rawBudgetMs(2500) == 1000);

  // timeout=5000: 70%=3500, min=2500, max=4000 -> 3500
  assert(v5BudgetMs(5000) == 3500);
  assert(rawBudgetMs(5000) == 1500);

  // timeout=10000: 70%=7000, min=2500, max=9000 -> 7000
  assert(v5BudgetMs(10000) == 7000);
  assert(rawBudgetMs(10000) == 3000);

  // timeout=20000: 70%=14000, min=2500, max=19000 -> 14000
  assert(v5BudgetMs(20000) == 14000);
  assert(rawBudgetMs(20000) == 6000);

  printf("TransportBudget tests passed\n");
}
#endif
