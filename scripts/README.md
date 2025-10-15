# Barrier Scripts

This directory contains helpful scripts for working with Barrier.

## Scripts

### analyze_report.py

Python script to analyze and display Barrier protection reports in a human-readable format.

**Usage:**
```bash
python3 analyze_report.py <report.json>
```

**Example:**
```bash
barrier myapp.bc -o protected.bc --all-protections --report=report.json
python3 scripts/analyze_report.py report.json
```

**Output:**
```
======================================================================
BARRIER PROTECTION REPORT ANALYSIS
======================================================================

Input File:  myapp.bc
Output File: protected.bc
Timestamp:   2025-10-15T10:30:00Z
Version:     1.0.0

STATISTICS
----------------------------------------------------------------------
Total Functions:      45
Protected Functions:  12
Hotspots Identified:  8
Strings Encrypted:    23

Protection Coverage:  26.7%

HOTSPOTS (Critical Functions)
----------------------------------------------------------------------

1. validateLicense
   Complexity Score:  15
   Centrality Score:  0.85
   Protections:       ControlFlowFlattening, BogusCodeInsertion
...
```

### demo.sh

Demonstration script that creates a sample application, protects it with Barrier, and shows the results.

**Usage:**
```bash
# Make sure Barrier is built first
./quickstart.sh

# Run the demo
bash scripts/demo.sh
```

**What it does:**
1. Creates a demo application with password validation
2. Compiles to LLVM IR
3. Applies Barrier protection
4. Compares protected vs unprotected binaries
5. Shows string encryption in action
6. Generates and analyzes protection report

**Requirements:**
- Barrier must be built in `build/` directory
- Clang compiler
- Python 3 (optional, for report analysis)

## Adding Your Own Scripts

Feel free to add more utility scripts! Common ideas:

- Batch processing multiple files
- Integration with build systems
- Performance benchmarking
- Automated testing
- Report comparison

Make scripts executable:
```bash
chmod +x scripts/your_script.sh
```
