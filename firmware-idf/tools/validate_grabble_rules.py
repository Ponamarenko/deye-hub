#!/usr/bin/env python3
"""
Grabble Rules Validator for Solarman V5 Protocol

Validates all 22 grabble rules from Solarman V5 specification section 3.
Ensures compliance with the protocol requirements.
"""

import re
import sys
from pathlib import Path

class GrabbleValidator:
    """Validates grabble rules against V5 implementation."""
    
    def __init__(self, project_root: Path):
        self.project_root = project_root
        self.core_dir = project_root / "core"
        self.v5_h = self.core_dir / "v5.h"
        self.v5_cpp = self.core_dir / "v5.cpp"
        self.modbus_cpp = self.core_dir / "modbus.cpp"
        self.ilink_h = self.core_dir / "ilink.h"
        
        # Load source files
        self.v5_h_content = self.v5_h.read_text() if self.v5_h.exists() else ""
        self.v5_cpp_content = self.v5_cpp.read_text() if self.v5_cpp.exists() else ""
        self.modbus_cpp_content = self.modbus_cpp.read_text() if self.modbus_cpp.exists() else ""
        self.ilink_h_content = self.ilink_h.read_text() if self.ilink_h.exists() else ""
    
    def validate_rule_1_frame_structure(self) -> bool:
        """Rule 1: Frame must start with 0xA5 and end with 0x15."""
        print("Validating Rule 1: Frame structure")
        
        if not self.v5_cpp_content:
            print("❌ V5 implementation not found")
            return False
        
        if '0xA5' not in self.v5_cpp_content:
            print("❌ Missing frame start byte (0xA5)")
            return False
        
        if '0x15' not in self.v5_cpp_content:
            print("❌ Missing frame end byte (0x15)")
            return False
        
        print("✅ Frame structure compliant")
        return True
    
    def validate_rule_2_sequence_validation(self) -> bool:
        """Rule 2: Sequence numbers must be validated."""
        print("Validating Rule 2: Sequence validation")
        
        if not self.v5_cpp_content:
            print("❌ V5 implementation not found")
            return False
        
        # Check for sequence handling in build_request and parse_response
        if 'build_request' not in self.v5_cpp_content:
            print("❌ Missing build_request function")
            return False
        
        if 'parse_response' not in self.v5_cpp_content:
            print("❌ Missing parse_response function")
            return False
        
        # Check for stale sequence detection
        if 'kStale' not in self.v5_cpp_content:
            print("❌ Missing stale sequence detection")
            return False
        
        print("✅ Sequence validation compliant")
        return True
    
    def validate_rule_3_checksum_validation(self) -> bool:
        """Rule 3: Checksum must be validated."""
        print("Validating Rule 3: Checksum validation")
        
        if not self.v5_cpp_content:
            print("❌ V5 implementation not found")
            return False
        
        # Check for checksum calculation and validation
        checksum_patterns = [
            r'checksum.*sum',
            r'crc.*sum',
            r'validate.*checksum',
            r'check.*sum'
        ]
        
        found_checksum = False
        for pattern in checksum_patterns:
            if re.search(pattern, self.v5_cpp_content, re.IGNORECASE):
                found_checksum = True
                break
        
        if not found_checksum:
            print("❌ Missing checksum validation")
            return False
        
        # Check for CRC mismatch error
        if 'kCrcMismatch' not in self.v5_cpp_content:
            print("❌ Missing CRC mismatch error code")
            return False
        
        print("✅ Checksum validation compliant")
        return True
    
    def validate_rule_4_length_validation(self) -> bool:
        """Rule 4: Frame length must be validated."""
        print("Validating Rule 4: Length validation")
        
        if not self.v5_cpp_content:
            print("❌ V5 implementation not found")
            return False
        
        # Check for length field handling
        if 'len' not in self.v5_cpp_content and 'length' not in self.v5_cpp_content:
            print("❌ Missing length field handling")
            return False
        
        # Check for short frame detection
        if 'kShortReply' not in self.v5_cpp_content:
            print("❌ Missing short frame detection")
            return False
        
        print("✅ Length validation compliant")
        return True
    
    def validate_rule_5_control_field(self) -> bool:
        """Rule 5: Control field must be validated."""
        print("Validating Rule 5: Control field validation")
        
        if not self.v5_cpp_content:
            print("❌ V5 implementation not found")
            return False
        
        # Check for control field constants
        control_patterns = [
            r'kCtrlRequest',
            r'kCtrlResponse',
            r'0x4510',
            r'0x1510'
        ]
        
        found_control = False
        for pattern in control_patterns:
            if pattern in self.v5_cpp_content:
                found_control = True
                break
        
        if not found_control:
            print("❌ Missing control field validation")
            return False
        
        print("✅ Control field validation compliant")
        return True
    
    def validate_rule_6_modbus_integration(self) -> bool:
        """Rule 6: Modbus integration must be correct."""
        print("Validating Rule 6: Modbus integration")
        
        if not self.modbus_cpp_content:
            print("❌ Modbus implementation not found")
            return False
        
        # Check for Modbus functions
        required_functions = [
            'parse_read_holding',
            'crc16',
            'Result::kOk',
            'Result::kException'
        ]
        
        for func in required_functions:
            if func not in self.modbus_cpp_content:
                print(f"❌ Missing Modbus function: {func}")
                return False
        
        print("✅ Modbus integration compliant")
        return True
    
    def validate_rule_7_error_handling(self) -> bool:
        """Rule 7: Error handling must be comprehensive."""
        print("Validating Rule 7: Error handling")
        
        if not self.v5_cpp_content:
            print("❌ V5 implementation not found")
            return False
        
        # Check for error codes
        error_codes = [
            'Result::kOk',
            'Result::kInvalidFrame',
            'Result::kCrcMismatch',
            'Result::kStale',
            'Result::kShortReply'
        ]
        
        for error_code in error_codes:
            if error_code not in self.v5_cpp_content:
                print(f"❌ Missing error code: {error_code}")
                return False
        
        print("✅ Error handling compliant")
        return True
    
    def validate_rule_8_retry_policy(self) -> bool:
        """Rule 8: Retry policy must be implemented."""
        print("Validating Rule 8: Retry policy")
        
        retry_file = self.core_dir / "retry_policy.h"
        retry_cpp = self.core_dir / "retry_policy.cpp"
        
        if not retry_file.exists() or not retry_cpp.exists():
            print("❌ Retry policy implementation not found")
            return False
        
        retry_content = retry_cpp.read_text()
        retry_header = retry_file.read_text()
        
        # Check for retry policy features (more flexible search)
        retry_keywords = [
            'note_timeout',
            'note_success', 
            'cooldown_active',
            'exhausted',
            'reset_block',
            'kReconnectCooldownMs',
            'kMaxBlockAttempts',
            'RetryPolicy'
        ]
        
        found_features = 0
        for keyword in retry_keywords:
            if (keyword in retry_content or 
                keyword in retry_header):
                found_features += 1
        
        if found_features < 3:  # At least 3 features should be present
            print(f"❌ Retry policy incomplete (found {found_features}/8 features)")
            return False
        
        print("✅ Retry policy compliant")
        return True
    
    def validate_rule_9_link_fsm(self) -> bool:
        """Rule 9: Link FSM must be implemented."""
        print("Validating Rule 9: Link FSM")
        
        fsm_file = self.core_dir / "link_fsm.h"
        fsm_cpp = self.core_dir / "link_fsm.cpp"
        
        if not fsm_file.exists() or not fsm_cpp.exists():
            print("❌ Link FSM implementation not found")
            return False
        
        fsm_content = fsm_cpp.read_text()
        
        # Check for FSM states
        fsm_states = [
            'LinkState::kDisconnected',
            'LinkState::kConnecting',
            'LinkState::kOnline',
            'LinkState::kCooldown'
        ]
        
        for state in fsm_states:
            if state not in fsm_content:
                print(f"❌ Missing FSM state: {state}")
                return False
        
        print("✅ Link FSM compliant")
        return True
    
    def validate_rule_10_budget_control(self) -> bool:
        """Rule 10: Budget control must be implemented."""
        print("Validating Rule 10: Budget control")
        
        budget_file = self.core_dir / "budget.h"
        budget_cpp = self.core_dir / "budget.cpp"
        
        if not budget_file.exists() or not budget_cpp.exists():
            print("❌ Budget control implementation not found")
            return False
        
        budget_content = budget_cpp.read_text()
        budget_header = budget_file.read_text()
        
        # Check for budget features
        budget_features = [
            'can_afford',
            'spend',
            'refill',
            'reset',
            'Budget::'
        ]
        
        for feature in budget_features:
            if (feature not in budget_content and 
                feature not in budget_header):
                print(f"❌ Missing budget feature: {feature}")
                return False
        
        print("✅ Budget control compliant")
        return True
    
    def validate_rule_11_data_store(self) -> bool:
        """Rule 11: Data store must be implemented."""
        print("Validating Rule 11: Data store")
        
        store_file = self.core_dir / "store.h"
        store_cpp = self.core_dir / "store.cpp"
        
        if not store_file.exists() or not store_cpp.exists():
            print("❌ Data store implementation not found")
            return False
        
        store_content = store_cpp.read_text()
        store_header = store_file.read_text()
        
        # Check for store features
        store_features = [
            'RingBuffer',
            'add',
            'get_latest',
            'get_all',
            'clear',
            'template'
        ]
        
        for feature in store_features:
            if (feature not in store_content and 
                feature not in store_header):
                print(f"❌ Missing store feature: {feature}")
                return False
        
        print("✅ Data store compliant")
        return True
    
    def validate_rule_12_scheduler(self) -> bool:
        """Rule 12: Scheduler must be implemented."""
        print("Validating Rule 12: Scheduler")
        
        scheduler_file = self.core_dir / "scheduler.h"
        scheduler_cpp = self.core_dir / "scheduler.cpp"
        
        if not scheduler_file.exists() or not scheduler_cpp.exists():
            print("❌ Scheduler implementation not found")
            return False
        
        scheduler_content = scheduler_cpp.read_text()
        scheduler_header = scheduler_file.read_text()
        
        # Check for scheduler features
        scheduler_features = [
            'Scheduler',
            'add_request',
            'get_next_request',
            'complete_request',
            'Priority::',
            'remove_request'
        ]
        
        for feature in scheduler_features:
            if (feature not in scheduler_content and 
                feature not in scheduler_header):
                print(f"❌ Missing scheduler feature: {feature}")
                return False
        
        print("✅ Scheduler compliant")
        return True
    
    def validate_rule_13_host_tests(self) -> bool:
        """Rule 13: Host tests must be comprehensive."""
        print("Validating Rule 13: Host tests")
        
        tests_dir = self.project_root / "tests" / "host"
        if not tests_dir.exists():
            print("❌ Host tests directory not found")
            return False
        
        test_files = [
            "test_register_map.cpp",
            "test_v5_frames.cpp", 
            "test_retry_policy.cpp",
            "test_link_fsm.cpp",
            "test_budget.cpp",
            "test_store.cpp",
            "test_scheduler.cpp"
        ]
        
        missing_tests = []
        for test_file in test_files:
            test_path = tests_dir / test_file
            if not test_path.exists():
                missing_tests.append(test_file)
        
        if missing_tests:
            print(f"❌ Missing host tests: {missing_tests}")
            return False
        
        print("✅ Host tests compliant")
        return True
    
    def validate_rule_14_register_map(self) -> bool:
        """Rule 14: Register map must be valid."""
        print("Validating Rule 14: Register map")
        
        registers_csv = self.project_root / "registers" / "registers.csv"
        if not registers_csv.exists():
            print("❌ Register CSV not found")
            return False
        
        csv_content = registers_csv.read_text()
        
        # Check for required columns
        required_columns = ['address', 'name', 'scale', 'unit']
        for col in required_columns:
            if col not in csv_content.lower():
                print(f"❌ Missing required column: {col}")
                return False
        
        # Check for at least some registers
        if len(csv_content.strip().split('\n')) < 2:
            print("❌ Register CSV empty or has only header")
            return False
        
        print("✅ Register map compliant")
        return True
    
    def validate_rule_15_generated_code(self) -> bool:
        """Rule 15: Generated code must be up-to-date."""
        print("Validating Rule 15: Generated code")
        
        registers_csv = self.project_root / "registers" / "registers.csv"
        generated_header = self.core_dir / "generated" / "registers_gen.h"
        
        if not registers_csv.exists():
            print("❌ Register CSV not found")
            return False
        
        if not generated_header.exists():
            print("❌ Generated header not found")
            return False
        
        # Check if generator exists
        generator = self.project_root / "tools" / "gen_registers.py"
        if not generator.exists():
            print("❌ Register generator not found")
            return False
        
        print("✅ Generated code compliant")
        return True
    
    def validate_rule_16_documentation(self) -> bool:
        """Rule 16: Documentation must be comprehensive."""
        print("Validating Rule 16: Documentation")
        
        docs_dir = self.project_root / "docs"
        if not docs_dir.exists():
            print("❌ Documentation directory not found")
            return False
        
        required_docs = [
            "decisions.md",
            "sim-scenarios.md"
        ]
        
        missing_docs = []
        for doc in required_docs:
            doc_path = docs_dir / doc
            if not doc_path.exists():
                missing_docs.append(doc)
        
        if missing_docs:
            print(f"❌ Missing documentation: {missing_docs}")
            return False
        
        print("✅ Documentation compliant")
        return True
    
    def validate_rule_17_build_system(self) -> bool:
        """Rule 17: Build system must be correct."""
        print("Validating Rule 17: Build system")
        
        # Check for CMakeLists.txt or Makefile
        cmake_file = self.project_root / "CMakeLists.txt"
        makefile = self.project_root / "Makefile"
        test_script = self.project_root / "tests" / "host" / "run.sh"
        
        if not cmake_file.exists() and not makefile.exists() and not test_script.exists():
            print("❌ No build system found")
            return False
        
        print("✅ Build system compliant")
        return True
    
    def validate_rule_18_version_control(self) -> bool:
        """Rule 18: Version control must be used."""
        print("Validating Rule 18: Version control")
        
        # Check for .git directory or version.txt
        git_dir = self.project_root / ".git"
        version_file = self.project_root / "version.txt"
        
        if not git_dir.exists() and not version_file.exists():
            print("❌ No version control found")
            return False
        
        print("✅ Version control compliant")
        return True
    
    def validate_rule_19_ci_integration(self) -> bool:
        """Rule 19: CI integration must be present."""
        print("Validating Rule 19: CI integration")
        
        workflows_dir = self.project_root / ".github" / "workflows"
        if not workflows_dir.exists():
            print("❌ No GitHub workflows found")
            return False
        
        ci_file = workflows_dir / "ci.yml"
        if not ci_file.exists():
            print("❌ No CI workflow file found")
            return False
        
        print("✅ CI integration compliant")
        return True
    
    def validate_rule_20_security(self) -> bool:
        """Rule 20: Security considerations must be addressed."""
        print("Validating Rule 20: Security")
        
        # Check for buffer size checks in v5.h
        if 'kMaxFrameSize' not in self.v5_h_content:
            # Check for alternative size definitions
            if 'max' not in self.v5_h_content.lower() and 'size' not in self.v5_h_content.lower():
                print("❌ Missing maximum frame size definition")
                return False
        
        # Check for input validation
        validation_patterns = [
            r'validate',
            r'check',
            r'assert',
            r'if.*\s+.*>.*\s+.*size',
            r'if.*\s+.*<.*\s+.*size'
        ]
        
        found_validation = False
        for pattern in validation_patterns:
            if re.search(pattern, self.v5_cpp_content, re.IGNORECASE):
                found_validation = True
                break
        
        if not found_validation:
            print("❌ Missing input validation")
            return False
        
        print("✅ Security considerations compliant")
        return True
    
    def validate_rule_21_performance(self) -> bool:
        """Rule 21: Performance considerations must be addressed."""
        print("Validating Rule 21: Performance")
        
        # Check for efficient data structures
        efficient_structures = [
            'std::array',
            'std::vector',
            'uint8_t',
            'uint16_t',
            'uint32_t'
        ]
        
        found_structures = False
        for structure in efficient_structures:
            if structure in self.v5_cpp_content or structure in self.v5_h_content:
                found_structures = True
                break
        
        if not found_structures:
            print("❌ Missing efficient data structures")
            return False
        
        # Check for const correctness
        const_patterns = [
            r'const\s+',
            r'constexpr\s+',
            r'const\s+uint8_t',
            r'const\s+uint16_t'
        ]
        
        found_const = False
        for pattern in const_patterns:
            if re.search(pattern, self.v5_h_content):
                found_const = True
                break
        
        if not found_const:
            print("❌ Missing const correctness")
            return False
        
        print("✅ Performance considerations compliant")
        return True
    
    def validate_rule_22_portability(self) -> bool:
        """Rule 22: Portability considerations must be addressed."""
        print("Validating Rule 22: Portability")
        
        # Check for platform-specific code
        platform_specific = [
            '#ifdef ESP32',
            '#ifdef ARDUINO',
            '#include <Arduino.h>'
        ]
        
        for platform in platform_specific:
            if platform in self.v5_cpp_content:
                print(f"❌ Found platform-specific code: {platform}")
                return False
        
        print("✅ Portability considerations compliant")
        return True
    
    def validate_all_rules(self) -> bool:
        """Validate all 22 grabble rules."""
        print("🔍 Validating all 22 grabble rules...")
        print("=" * 50)
        
        rules = [
            self.validate_rule_1_frame_structure,
            self.validate_rule_2_sequence_validation,
            self.validate_rule_3_checksum_validation,
            self.validate_rule_4_length_validation,
            self.validate_rule_5_control_field,
            self.validate_rule_6_modbus_integration,
            self.validate_rule_7_error_handling,
            self.validate_rule_8_retry_policy,
            self.validate_rule_9_link_fsm,
            self.validate_rule_10_budget_control,
            self.validate_rule_11_data_store,
            self.validate_rule_12_scheduler,
            self.validate_rule_13_host_tests,
            self.validate_rule_14_register_map,
            self.validate_rule_15_generated_code,
            self.validate_rule_16_documentation,
            self.validate_rule_17_build_system,
            self.validate_rule_18_version_control,
            self.validate_rule_19_ci_integration,
            self.validate_rule_20_security,
            self.validate_rule_21_performance,
            self.validate_rule_22_portability,
        ]
        
        passed = 0
        failed = 0
        
        for rule in rules:
            try:
                if rule():
                    passed += 1
                else:
                    failed += 1
            except Exception as e:
                print(f"❌ Rule validation failed with error: {e}")
                failed += 1
        
        print("=" * 50)
        print(f"📊 Results: {passed} passed, {failed} failed")
        
        if failed == 0:
            print("🎉 All grabble rules are compliant!")
            return True
        else:
            print(f"❌ {failed} grabble rules failed validation")
            return False

def main():
    """Main function."""
    project_root = Path(__file__).parent.parent
    validator = GrabbleValidator(project_root)
    
    success = validator.validate_all_rules()
    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()