#!/usr/bin/env python3
"""
Example script to analyze Barrier protection reports
"""

import json
import sys
from pathlib import Path

def analyze_report(report_path):
    """Analyze and display Barrier protection report"""
    
    with open(report_path, 'r') as f:
        report = json.load(f)
    
    print("=" * 70)
    print("BARRIER PROTECTION REPORT ANALYSIS")
    print("=" * 70)
    print()
    
    # Basic information
    print(f"Input File:  {report['input_file']}")
    print(f"Output File: {report['output_file']}")
    print(f"Timestamp:   {report['timestamp']}")
    print(f"Version:     {report['version']}")
    print()
    
    # Statistics
    stats = report['statistics']
    print("STATISTICS")
    print("-" * 70)
    print(f"Total Functions:      {stats['total_functions']}")
    print(f"Protected Functions:  {stats['protected_functions']}")
    print(f"Hotspots Identified:  {stats['hotspots_identified']}")
    print(f"Strings Encrypted:    {stats['strings_encrypted']}")
    print()
    
    protection_percentage = (stats['protected_functions'] / stats['total_functions'] * 100 
                            if stats['total_functions'] > 0 else 0)
    print(f"Protection Coverage:  {protection_percentage:.1f}%")
    print()
    
    # Hotspots
    hotspots = report['hotspots']
    print("HOTSPOTS (Critical Functions)")
    print("-" * 70)
    
    if not hotspots:
        print("No hotspots identified")
    else:
        for i, hotspot in enumerate(hotspots, 1):
            print(f"\n{i}. {hotspot['function']}")
            print(f"   Complexity Score:  {hotspot['complexity_score']}")
            print(f"   Centrality Score:  {hotspot['centrality_score']:.2f}")
            print(f"   Protections:       {', '.join(hotspot['protections'])}")
    
    print()
    print("=" * 70)
    
    # Summary recommendations
    print("\nRECOMMENDATIONS")
    print("-" * 70)
    
    if protection_percentage < 20:
        print("✓ Low protection overhead - good for performance-critical apps")
        print("! Consider increasing protection for sensitive applications")
    elif protection_percentage < 50:
        print("✓ Balanced protection - suitable for most commercial applications")
    else:
        print("✓ High protection coverage - strong security")
        print("! Monitor performance impact in production")
    
    if stats['strings_encrypted'] > 0:
        print("✓ Strings are encrypted - harder to analyze binary")
    else:
        print("! No strings encrypted - consider enabling string encryption")
    
    print()

if __name__ == '__main__':
    if len(sys.argv) != 2:
        print("Usage: python analyze_report.py <report.json>")
        sys.exit(1)
    
    report_path = Path(sys.argv[1])
    
    if not report_path.exists():
        print(f"Error: File not found: {report_path}")
        sys.exit(1)
    
    try:
        analyze_report(report_path)
    except json.JSONDecodeError as e:
        print(f"Error: Invalid JSON: {e}")
        sys.exit(1)
    except KeyError as e:
        print(f"Error: Missing field in report: {e}")
        sys.exit(1)
