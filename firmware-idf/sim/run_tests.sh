#!/bin/bash
# Run LSW5 simulator tests

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=== LSW5 Simulator Tests ==="

# Start simulator in background
echo "Starting LSW5 simulator..."
python3 lsw5_sim.py &
SIM_PID=$!
echo "Simulator PID: $SIM_PID"

# Wait for simulator to start
echo "Waiting for simulator to start..."
sleep 2

# Run test client
echo "Running test client..."
python3 test_lsw5_client.py

# Stop simulator
echo "Stopping simulator..."
kill $SIM_PID 2>/dev/null || true
wait $SIM_PID 2>/dev/null || true

echo "All tests completed!"