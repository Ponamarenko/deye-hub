#!/bin/bash
# Comprehensive grabble rules validation

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."

echo "=== Grabble Rules Validation ==="

# Run the Python validator
echo "Running grabble rules validator..."
python3 tools/validate_grabble_rules.py

if [ $? -eq 0 ]; then
    echo "✅ All grabble rules passed validation"
    exit 0
else
    echo "❌ Some grabble rules failed validation"
    exit 1
fi