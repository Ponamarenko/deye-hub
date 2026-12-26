#!/usr/bin/env python3
"""
API Baseline Capture Tool for Deye Hub 3.0

Captures API responses from existing 1.7.x firmware for compatibility testing.
Owner should run this on their 1.7.x board and send results to agent.
"""

import requests
import json
import time
from pathlib import Path
from typing import Dict, Any, Optional
import argparse

class APICapture:
    """Captures API endpoints from Deye Hub firmware."""
    
    def __init__(self, base_url: str = "http://192.168.1.100", timeout: float = 10.0):
        self.base_url = base_url.rstrip('/')
        self.timeout = timeout
        self.session = requests.Session()
        self.session.headers.update({
            'User-Agent': 'DeyeHub3.0-Bot/1.0',
            'Accept': 'application/json',
            'Content-Type': 'application/json'
        })
    
    def capture_endpoint(self, endpoint: str, method: str = "GET", data: Optional[Dict] = None) -> Dict[str, Any]:
        """Capture a single API endpoint."""
        url = f"{self.base_url}{endpoint}"
        
        try:
            if method.upper() == "GET":
                response = self.session.get(url, timeout=self.timeout)
            elif method.upper() == "POST":
                response = self.session.post(url, json=data, timeout=self.timeout)
            else:
                return {"error": f"Unsupported method: {method}"}
            
            result = {
                "endpoint": endpoint,
                "method": method,
                "status_code": response.status_code,
                "headers": dict(response.headers),
                "content": response.text,
                "json": None,
                "timestamp": time.time(),
                "success": response.status_code < 400
            }
            
            # Try to parse as JSON
            try:
                result["json"] = response.json()
            except:
                pass
            
            return result
            
        except requests.exceptions.RequestException as e:
            return {
                "endpoint": endpoint,
                "method": method,
                "error": str(e),
                "timestamp": time.time(),
                "success": False
            }
    
    def capture_all_endpoints(self) -> Dict[str, Any]:
        """Capture all required API endpoints."""
        endpoints = {
            "/api/live": "GET",
            "/api/settings": "GET", 
            "/api/system": "GET",
            "/api/registers": "GET",
            "/api/log": "GET"
        }
        
        results = {}
        for endpoint, method in endpoints.items():
            print(f"Capturing {method} {endpoint}...")
            results[endpoint] = self.capture_endpoint(endpoint, method)
            time.sleep(0.5)  # Small delay between requests
        
        return results
    
    def save_results(self, results: Dict[str, Any], output_dir: Path):
        """Save captured results to files."""
        output_dir.mkdir(parents=True, exist_ok=True)
        
        timestamp = time.strftime("%Y%m%d_%H%M%S")
        baseline_file = output_dir / f"baseline_{timestamp}.json"
        
        # Save complete results
        with open(baseline_file, 'w', encoding='utf-8') as f:
            json.dump(results, f, indent=2, ensure_ascii=False)
        
        # Save individual endpoint files for easy comparison
        for endpoint, result in results.items():
            endpoint_safe = endpoint.replace('/', '_').replace(' ', '_')
            endpoint_file = output_dir / f"{endpoint_safe}_{timestamp}.json"
            with open(endpoint_file, 'w', encoding='utf-8') as f:
                json.dump(result, f, indent=2, ensure_ascii=False)
        
        # Save README with instructions
        readme_content = f"""# Deye Hub 3.0 API Baseline
Captured: {time.strftime('%Y-%m-%d %H:%M:%S')}
Base URL: {self.base_url}

## Endpoints Captured:
{chr(10).join(f"- {endpoint}" for endpoint in results.keys())}

## Instructions:
1. Copy this entire baseline/ directory to the agent
2. Agent will create compatibility tests based on these responses
3. Do not modify these files - they represent the 1.7.x behavior

## Files:
- baseline_{timestamp}.json - Complete capture
- *_baseline_{timestamp}.json - Individual endpoint captures
"""
        
        readme_file = output_dir / "README_RU.md"
        with open(readme_file, 'w', encoding='utf-8') as f:
            f.write(readme_content)
        
        print(f"Baseline saved to: {baseline_file}")
        return baseline_file

def main():
    parser = argparse.ArgumentParser(description="Capture API baseline from Deye Hub 1.7.x")
    parser.add_argument("--url", default="http://192.168.1.100", 
                       help="Base URL of the Deye Hub (default: http://192.168.1.100)")
    parser.add_argument("--output", default="baseline", 
                       help="Output directory for baseline files (default: baseline)")
    parser.add_argument("--timeout", type=float, default=10.0,
                       help="Request timeout in seconds (default: 10.0)")
    
    args = parser.parse_args()
    
    print(f"🔍 Capturing API baseline from {args.url}")
    print("⚠️  Make sure the Deye Hub 1.7.x is running and accessible")
    print("📋 This will capture: /api/live, /api/settings, /api/system, /api/registers, /api/log")
    print()
    
    capture = APICapture(args.url, args.timeout)
    results = capture.capture_all_endpoints()
    
    output_dir = Path(args.output)
    baseline_file = capture.save_results(results, output_dir)
    
    print()
    print("✅ Baseline capture completed!")
    print(f"📁 Results saved to: {output_dir}")
    print()
    print("📋 Send these files to the agent for compatibility testing:")
    print(f"   - {baseline_file}")
    print(f"   - {output_dir}/README_RU.md")
    print()
    print("🔗 Next steps:")
    print("   1. Agent will create compatibility tests")
    print("   2. Tests will validate 3.0.0 API against 1.7.x baseline")
    print("   3. Ensure full compatibility with existing portal")

if __name__ == "__main__":
    main()