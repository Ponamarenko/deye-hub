#!/usr/bin/env python3
"""
Compatibility Checker for Deye Hub 3.0 vs 1.7.x

Compares 3.0.0 API responses against 1.7.x baseline to ensure compatibility.
"""

import json
import sys
from pathlib import Path
from typing import Dict, Any, List, Optional
import argparse

class CompatibilityChecker:
    """Checks API compatibility between 3.0.0 and 1.7.x."""
    
    def __init__(self, baseline_dir: Path):
        self.baseline_dir = baseline_dir
        self.baseline_data = self.load_baseline_data()
    
    def load_baseline_data(self) -> Dict[str, Any]:
        """Load baseline data from files."""
        baseline = {}
        
        # Load main baseline file
        baseline_files = list(self.baseline_dir.glob("baseline_*.json"))
        
        if not baseline_files:
            raise FileNotFoundError(f"No baseline files found in {self.baseline_dir}")
        
        # Use the most recent baseline file
        latest_baseline = max(baseline_files, key=lambda x: x.stat().st_mtime)
        with open(latest_baseline, 'r', encoding='utf-8') as f:
            baseline = json.load(f)
        
        # Load individual endpoint files
        for endpoint_file in self.baseline_dir.glob("*_baseline_*.json"):
            if endpoint_file.name != latest_baseline.name:
                endpoint_name = endpoint_file.stem.replace("_baseline_", "_").split("_")[0]
                with open(endpoint_file, 'r', encoding='utf-8') as f:
                    baseline[endpoint_name] = json.load(f)
        
        return baseline
    
    def check_endpoint_compatibility(self, endpoint: str, response: Dict[str, Any]) -> Dict[str, Any]:
        """Check compatibility for a single endpoint."""
        result = {
            "endpoint": endpoint,
            "status": "unknown",
            "issues": [],
            "recommendations": []
        }
        
        if endpoint not in self.baseline_data:
            result["status"] = "new_endpoint"
            result["recommendations"].append("New endpoint - document the changes")
            return result
        
        baseline = self.baseline_data[endpoint]
        
        # Check status code
        if response["status_code"] != baseline["status_code"]:
            result["issues"].append(f"Status code mismatch: {response['status_code']} vs {baseline['status_code']}")
        
        # Check content type
        if "headers" in response and "headers" in baseline:
            resp_content_type = response["headers"].get("Content-Type", "")
            baseline_content_type = baseline["headers"].get("Content-Type", "")
            
            if resp_content_type != baseline_content_type:
                result["issues"].append(f"Content-Type mismatch: {resp_content_type} vs {baseline_content_type}")
        
        # Check JSON structure (if both are JSON)
        if "json" in response and "json" in baseline and response["json"] and baseline["json"]:
            json_issues = self.compare_json_structures(baseline["json"], response["json"])
            result["issues"].extend(json_issues)
        
        # Check response time (performance)
        if "timestamp" in response and "timestamp" in baseline:
            resp_time = response["timestamp"]
            baseline_time = baseline["timestamp"]
            time_diff = abs(resp_time - baseline_time)
            
            if time_diff > 5000:  # 5 seconds difference
                result["issues"].append(f"Response time significantly different: {time_diff}ms")
        
        # Determine overall status
        if not result["issues"]:
            result["status"] = "compatible"
        else:
            result["status"] = "incompatible"
        
        return result
    
    def compare_json_structures(self, baseline: Dict[str, Any], response: Dict[str, Any], path: str = "") -> List[str]:
        """Compare JSON structures recursively."""
        issues = []
        
        # Check missing fields in response
        for key in baseline:
            full_path = f"{path}.{key}" if path else key
            
            if key not in response:
                issues.append(f"Missing field in response: {full_path}")
                continue
            
            # Check types
            baseline_type = type(baseline[key]).__name__
            response_type = type(response[key]).__name__
            
            if baseline_type != response_type:
                issues.append(f"Type mismatch for {full_path}: {response_type} vs {baseline_type}")
            
            # Recurse into nested objects
            if isinstance(baseline[key], dict) and isinstance(response[key], dict):
                issues.extend(self.compare_json_structures(baseline[key], response[key], full_path))
            elif isinstance(baseline[key], list) and isinstance(response[key], list):
                if len(baseline[key]) != len(response[key]):
                    issues.append(f"Array length mismatch for {full_path}: {len(response[key])} vs {len(baseline[key])}")
        
        # Check for new fields in response
        for key in response:
            full_path = f"{path}.{key}" if path else key
            
            if key not in baseline:
                issues.append(f"New field in response: {full_path}")
        
        return issues
    
    def check_all_endpoints(self, test_responses: Dict[str, Any]) -> Dict[str, Any]:
        """Check compatibility for all endpoints."""
        results = {
            "summary": {
                "total_endpoints": 0,
                "compatible_endpoints": 0,
                "incompatible_endpoints": 0,
                "new_endpoints": 0
            },
            "endpoint_results": {}
        }
        
        for endpoint, response in test_responses.items():
            results["total_endpoints"] += 1
            endpoint_result = self.check_endpoint_compatibility(endpoint, response)
            results["endpoint_results"][endpoint] = endpoint_result
            
            if endpoint_result["status"] == "compatible":
                results["summary"]["compatible_endpoints"] += 1
            elif endpoint_result["status"] == "incompatible":
                results["summary"]["incompatible_endpoints"] += 1
            elif endpoint_result["status"] == "new_endpoint":
                results["summary"]["new_endpoints"] += 1
        
        return results
    
    def generate_report(self, results: Dict[str, Any]) -> str:
        """Generate a human-readable compatibility report."""
        report = []
        report.append("# Deye Hub 3.0 vs 1.7.x Compatibility Report")
        report.append("=" * 50)
        report.append()
        
        summary = results["summary"]
        report.append("## Summary")
        report.append(f"- Total endpoints tested: {summary['total_endpoints']}")
        report.append(f"- Compatible endpoints: {summary['compatible_endpoints']}")
        report.append(f"- Incompatible endpoints: {summary['incompatible_endpoints']}")
        report.append(f"- New endpoints: {summary['new_endpoints']}")
        report.append()
        
        if summary["incompatible_endpoints"] > 0:
            report.append("## Incompatible Endpoints")
            report.append()
            
            for endpoint, result in results["endpoint_results"].items():
                if result["status"] == "incompatible":
                    report.append(f"### {endpoint}")
                    report.append(f"**Status**: ❌ Incompatible")
                    report.append()
                    
                    if result["issues"]:
                        report.append("**Issues:**")
                        for issue in result["issues"]:
                            report.append(f"- {issue}")
                        report.append()
                    
                    if result["recommendations"]:
                        report.append("**Recommendations:**")
                        for rec in result["recommendations"]:
                            report.append(f"- {rec}")
                        report.append()
        
        if summary["new_endpoints"] > 0:
            report.append("## New Endpoints")
            report.append()
            
            for endpoint, result in results["endpoint_results"].items():
                if result["status"] == "new_endpoint":
                    report.append(f"### {endpoint}")
                    report.append(f"**Status**: ℹ️ New endpoint")
                    report.append()
                    
                    if result["recommendations"]:
                        report.append("**Recommendations:**")
                        for rec in result["recommendations"]:
                            report.append(f"- {rec}")
                        report.append()
        
        if summary["compatible_endpoints"] == summary["total_endpoints"]:
            report.append("## ✅ All endpoints are compatible!")
            report.append("The 3.0.0 implementation maintains full compatibility with 1.7.x.")
        
        return "\n".join(report)

def main():
    parser = argparse.ArgumentParser(description="Check Deye Hub 3.0 compatibility with 1.7.x baseline")
    parser.add_argument("baseline_dir", help="Directory containing baseline files")
    parser.add_argument("--test-responses", help="JSON file with 3.0.0 test responses")
    parser.add_argument("--output", help="Output file for the compatibility report")
    
    args = parser.parse_args()
    
    baseline_dir = Path(args.baseline_dir)
    if not baseline_dir.exists():
        print(f"Error: Baseline directory not found: {baseline_dir}")
        sys.exit(1)
    
    try:
        checker = CompatibilityChecker(baseline_dir)
        
        if args.test_responses:
            # Load test responses and check compatibility
            with open(args.test_responses, 'r', encoding='utf-8') as f:
                test_responses = json.load(f)
            
            results = checker.check_all_endpoints(test_responses)
            report = checker.generate_report(results)
            
            if args.output:
                with open(args.output, 'w', encoding='utf-8') as f:
                    f.write(report)
                print(f"Compatibility report saved to: {args.output}")
            else:
                print(report)
            
            # Exit with appropriate code
            if results["summary"]["incompatible_endpoints"] > 0:
                sys.exit(1)
            else:
                sys.exit(0)
        
        else:
            print("No test responses provided. Use --test-responses to check compatibility.")
            print()
            print("Available baseline endpoints:")
            for endpoint in checker.baseline_data.keys():
                print(f"- {endpoint}")
            sys.exit(0)
            
    except Exception as e:
        print(f"Error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()