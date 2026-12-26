#!/usr/bin/env python3
"""
Grabble Rules Runner for CI

Runs the actual grabble rules validation and reports results.
"""

import sys
import subprocess
from pathlib import Path

def main():
    """Run grabble rules validation."""
    project_root = Path(__file__).parent.parent
    validator_path = project_root / "tools/ci/validate_grabble_rules.py"
    
    if not validator_path.exists():
        print("Error: Grabble rules validator not found at", validator_path)
        sys.exit(1)
    
    print("Running grabble rules validation...")
    result = subprocess.run([sys.executable, str(validator_path)], 
                          capture_output=True, text=True)
    
    print("=== Grabble Rules Validation Output ===")
    print(result.stdout)
    if result.stderr:
        print("=== Errors ===")
        print(result.stderr)
    
    return result.returncode

if __name__ == "__main__":
    sys.exit(main())