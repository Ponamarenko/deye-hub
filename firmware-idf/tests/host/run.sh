#!/usr/bin/env bash
# Host tests for pure firmware-core logic (C++17). No board, no ESP-IDF: plain g++.
# Usage: firmware-idf/tests/host/run.sh
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="${TMPDIR:-/tmp}/deye-hub-idf-host-tests"
mkdir -p "$out"

cxx="${CXX:-g++}"
status=0

for src in "$here"/test_*.cpp; do
  name="$(basename "$src" .cpp)"
  echo "== $name =="
  if ! "$cxx" -std=c++17 -O2 -Wall -Wextra -Werror -I"$root/components/deye_core/include" -I"$root/components/deye_core/src" -I"$root/core/generated" -o "$out/$name" "$src" "$root/components/deye_core/src/v5.cpp" "$root/components/deye_core/src/modbus.cpp" "$root/components/deye_core/src/link_fsm.cpp" "$root/components/deye_core/src/budget.cpp" "$root/components/deye_core/src/store.cpp" "$root/components/deye_core/src/scheduler.cpp" "$root/components/deye_core/src/survey.cpp"; then
    echo "$name: compile failed"
    status=1
    continue
  fi
  if ! "$out/$name"; then
    status=1
  fi
done

exit "$status"
