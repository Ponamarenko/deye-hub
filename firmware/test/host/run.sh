#!/usr/bin/env bash
# Host tests for pure firmware logic. No board, no PlatformIO: plain g++.
# Usage: firmware/test/host/run.sh
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="${TMPDIR:-/tmp}/deye-hub-host-tests"
mkdir -p "$out"

cxx="${CXX:-g++}"
status=0

for src in "$here"/test_*.cpp; do
  name="$(basename "$src" .cpp)"
  echo "== $name =="
  # Tests named *_transport compile real firmware sources against the host
  # stand-ins in stubs/ (Arduino API, WiFiClient with a scripted logger).
  extra=()
  case "$name" in
    *_transport) extra=(-I"$here/stubs" -I"$root/include" -Wno-sign-compare -Wno-unused-parameter) ;;
  esac
  if ! "$cxx" -std=c++11 -O2 -Wall -Wextra -Werror ${extra[@]+"${extra[@]}"} -I"$root/src" -o "$out/$name" "$src"; then
    echo "$name: compile failed"
    status=1
    continue
  fi
  if ! "$out/$name"; then
    status=1
  fi
done

exit "$status"
