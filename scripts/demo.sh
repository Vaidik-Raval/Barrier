#!/bin/bash
# Demonstration script for Barrier

set -e

echo "=== Barrier Demonstration Script ==="
echo ""

# Check if barrier is built
if [ ! -f "build/tools/barrier/barrier" ]; then
    echo "Error: Barrier not built. Please run ./quickstart.sh first"
    exit 1
fi

BARRIER="./build/tools/barrier/barrier"

# Create demo directory
mkdir -p demo
cd demo

echo "Step 1: Creating demo application..."

cat > demo.cpp << 'EOF'
#include <iostream>
#include <cstring>

// Sensitive function - will be identified as hotspot
bool validate_password(const char* password) {
    const char* secret = "SuperSecret123";
    
    if (!password) return false;
    
    // Complex validation logic
    int score = 0;
    for (size_t i = 0; i < strlen(password); i++) {
        score += password[i] * (i + 1);
        if (score > 1000) score %= 256;
    }
    
    return strcmp(password, secret) == 0;
}

// Standard function
int calculate_sum(int a, int b) {
    return a + b;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: demo <password>" << std::endl;
        return 1;
    }
    
    if (validate_password(argv[1])) {
        std::cout << "Access Granted!" << std::endl;
        int result = calculate_sum(10, 20);
        std::cout << "Result: " << result << std::endl;
        return 0;
    } else {
        std::cout << "Access Denied!" << std::endl;
        return 1;
    }
}
EOF

echo "Step 2: Compiling to LLVM IR..."
clang++ -O2 -emit-llvm -c demo.cpp -o demo.bc

echo "Step 3: Applying Barrier protection..."
$BARRIER demo.bc -o demo_protected.bc \
    --all-protections \
    --hotspot-threshold=medium \
    --report=report.json \
    --verbose

echo ""
echo "Step 4: Compiling protected binary..."
clang++ demo_protected.bc -o demo_protected
clang++ demo.bc -o demo_unprotected

echo ""
echo "Step 5: Comparing binaries..."
echo ""
echo "Unprotected binary size: $(du -h demo_unprotected | cut -f1)"
echo "Protected binary size:   $(du -h demo_protected | cut -f1)"
echo ""

echo "Strings in unprotected binary:"
strings demo_unprotected | grep -i "secret\|access\|password" || echo "  (none found)"
echo ""

echo "Strings in protected binary:"
strings demo_protected | grep -i "secret\|access\|password" || echo "  (strings are encrypted!)"
echo ""

echo "Step 6: Testing functionality..."
echo ""
echo "Testing unprotected:"
./demo_unprotected "SuperSecret123"
echo ""

echo "Testing protected:"
./demo_protected "SuperSecret123"
echo ""

echo "Step 7: Analyzing protection report..."
if command -v python3 &> /dev/null; then
    python3 ../scripts/analyze_report.py report.json
else
    echo "Report saved to: demo/report.json"
    echo "View with: cat demo/report.json | python -m json.tool"
fi

echo ""
echo "=== Demonstration Complete ==="
echo ""
echo "Files created in demo/ directory:"
echo "  - demo.cpp (source code)"
echo "  - demo.bc (LLVM bitcode)"
echo "  - demo_protected.bc (protected bitcode)"
echo "  - demo_unprotected (unprotected binary)"
echo "  - demo_protected (protected binary)"
echo "  - report.json (protection report)"
echo ""
echo "Try reverse engineering both binaries with a disassembler to see the difference!"
