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
  # Tests named *_transport or *_sequence_validation or test_modbus_write_blocking
  # compile real firmware sources against the host stubs/ (Arduino API, WiFiClient with a scripted logger).
  extra=()
  link_extra=()
  case "$name" in
    *_transport|*_sequence_validation|test_modbus_write_blocking|test_solarman_sequence_validation)
      extra=(-I"$here/stubs" -I"$root/include" -I"$root/src/transport" -Wno-sign-compare -Wno-unused-parameter) ;;
    test_ota_signature)
      extra=(-I"$root/include")
      link_extra=(-lsodium) ;;
  esac
  if ! "$cxx" -std=c++11 -O2 -Wall -Wextra -Werror ${extra[@]+"${extra[@]}"} -I"$root/src" -o "$out/$name" "$src" ${link_extra[@]+"${link_extra[@]}"}; then
    echo "$name: compile failed"
    status=1
    continue
  fi
  if ! "$out/$name"; then
    status=1
  fi
done

exit "$status"
