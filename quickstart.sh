#!/bin/bash

# Quick start script for Barrier
# This script helps you get started quickly

set -e

echo "=== Barrier Quick Start Script ==="
echo ""

# Check for LLVM
if ! command -v llvm-config &> /dev/null; then
    echo "Error: LLVM not found. Please install LLVM 17 or higher."
    echo "Visit: https://llvm.org/docs/GettingStarted.html"
    exit 1
fi

LLVM_VERSION=$(llvm-config --version)
echo "Found LLVM version: $LLVM_VERSION"

# Check for CMake
if ! command -v cmake &> /dev/null; then
    echo "Error: CMake not found. Please install CMake 3.20 or higher."
    exit 1
fi

echo ""
echo "Step 1: Creating build directory..."
mkdir -p build
cd build

echo ""
echo "Step 2: Configuring with CMake..."
LLVM_DIR=$(llvm-config --cmakedir)
cmake .. -DCMAKE_BUILD_TYPE=Release -DLLVM_DIR="$LLVM_DIR"

echo ""
echo "Step 3: Building Barrier..."
cmake --build . --config Release -j$(nproc)

echo ""
echo "=== Build Complete! ==="
echo ""
echo "Barrier executable: $(pwd)/tools/barrier/barrier"
echo ""
echo "Quick test:"
echo "  1. Create a simple C++ file"
echo "  2. Compile to LLVM IR: clang++ -emit-llvm -c yourfile.cpp -o yourfile.bc"
echo "  3. Protect: ./tools/barrier/barrier yourfile.bc -o protected.bc --all-protections"
echo "  4. Compile: clang++ protected.bc -o protected_program"
echo ""
echo "For more information, see docs/USAGE.md"
