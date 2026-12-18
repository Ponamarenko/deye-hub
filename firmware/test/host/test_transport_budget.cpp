// Host tests for transport timeout budget split (v5 vs raw fallback).
#include "../../include/TransportBudget.h"
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
  // <= 1000 ms: all of the budget goes to V5, raw gets nothing.
  assert(v5BudgetMs(500) == 500 && rawBudgetMs(500) == 0);
  assert(v5BudgetMs(1000) == 1000 && rawBudgetMs(1000) == 0);

  // 1500: 70% target 1050, minV5 2500, maxV5 500 -> leave-1000 cap wins.
  assert(v5BudgetMs(1500) == 500 && rawBudgetMs(1500) == 1000);
  // 2500: maxV5 1500 wins over minV5 2500.
  assert(v5BudgetMs(2500) == 1500 && rawBudgetMs(2500) == 1000);
  // 3000: maxV5 2000 wins.
  assert(v5BudgetMs(3000) == 2000 && rawBudgetMs(3000) == 1000);
  // 5000: 70% = 3500 fits between min 2500 and max 4000.
  assert(v5BudgetMs(5000) == 3500 && rawBudgetMs(5000) == 1500);
  // 10000: 70% = 7000, max 9000.
  assert(v5BudgetMs(10000) == 7000 && rawBudgetMs(10000) == 3000);

  std::cout << "TransportBudget tests passed!" << std::endl;
  return 0;
}
