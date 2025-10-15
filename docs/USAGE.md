# Usage Examples

This guide provides practical examples of using Barrier to protect your software.

## Table of Contents
1. [Basic Usage](#basic-usage)
2. [Protection Levels](#protection-levels)
3. [Real-World Examples](#real-world-examples)
4. [CI/CD Integration](#cicd-integration)
5. [Analyzing Results](#analyzing-results)

## Basic Usage

### Step 1: Compile to LLVM IR

First, compile your C/C++ code to LLVM bitcode:

```bash
# Generate LLVM IR (human-readable)
clang++ -O2 -emit-llvm -S myprogram.cpp -o myprogram.ll

# Or generate bitcode (binary format)
clang++ -O2 -emit-llvm -c myprogram.cpp -o myprogram.bc
```

### Step 2: Apply Barrier

```bash
# Apply all protections
barrier myprogram.bc -o myprogram_protected.bc --all-protections

# Generate a report
barrier myprogram.bc -o myprogram_protected.bc \
  --all-protections \
  --report=protection_report.json
```

### Step 3: Compile to Executable

```bash
# Compile the protected bitcode to native executable
clang++ myprogram_protected.bc -o myprogram_protected

# Run it
./myprogram_protected
```

## Protection Levels

### Minimal Protection (Performance Critical)

For applications where performance is paramount:

```bash
barrier input.bc -o output.bc \
  --bogus-code-insertion \
  --hotspot-threshold=high
```

**Result**: 
- Only most critical functions protected
- <5% performance overhead
- Basic protection against casual analysis

### Balanced Protection (Recommended)

For most commercial applications:

```bash
barrier input.bc -o output.bc \
  --all-protections \
  --hotspot-threshold=medium
```

**Result**:
- Critical functions get strong protection
- Standard functions get light protection
- ~10-15% performance overhead
- Good protection against automated tools

### Maximum Protection (High Security)

For license validation, DRM, critical infrastructure:

```bash
barrier input.bc -o output.bc \
  --control-flow-flattening \
  --bogus-code-insertion \
  --string-encryption \
  --hotspot-threshold=low \
  --verbose
```

**Result**:
- Most functions protected
- Very difficult to reverse engineer
- 20-30% performance overhead
- Strong protection against manual analysis

## Real-World Examples

### Example 1: License Validation

**Source Code** (`license.cpp`):
```cpp
#include <cstring>
#include <cstdint>

bool validate_license(const char* key) {
    if (!key || strlen(key) != 16) return false;
    
    uint32_t hash = 0;
    for (int i = 0; i < 16; i++) {
        hash = hash * 31 + key[i];
    }
    
    return hash == 0x12345678;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        return 1;
    }
    
    if (!validate_license(argv[1])) {
        printf("Invalid license!\n");
        return 1;
    }
    
    printf("License valid. Running application...\n");
    // Run actual application
    return 0;
}
```

**Protection**:
```bash
# Compile
clang++ -O2 -emit-llvm -c license.cpp -o license.bc

# Protect (the validate_license function will be auto-detected as sensitive)
barrier license.bc -o license_protected.bc \
  --all-protections \
  --report=license_report.json \
  --verbose

# Compile to executable
clang++ license_protected.bc -o license_protected
```

**Result**: The `validate_license` function will be heavily obfuscated, making it extremely difficult to bypass the license check.

### Example 2: Proprietary Algorithm

**Source Code** (`algorithm.cpp`):
```cpp
#include <vector>

// Proprietary compression algorithm
std::vector<uint8_t> compress_data(const std::vector<uint8_t>& input) {
    std::vector<uint8_t> output;
    
    // Complex proprietary logic
    for (size_t i = 0; i < input.size(); i++) {
        uint8_t byte = input[i];
        
        if (i > 0 && byte == input[i-1]) {
            // RLE encoding
            int count = 1;
            while (i + 1 < input.size() && 
                   input[i+1] == byte && 
                   count < 255) {
                count++;
                i++;
            }
            output.push_back(0xFF); // Marker
            output.push_back(count);
            output.push_back(byte);
        } else {
            output.push_back(byte);
        }
    }
    
    return output;
}

int main() {
    std::vector<uint8_t> data = {1, 1, 1, 2, 3, 3, 4};
    auto compressed = compress_data(data);
    return 0;
}
```

**Protection**:
```bash
clang++ -O2 -emit-llvm -c algorithm.cpp -o algorithm.bc

barrier algorithm.bc -o algorithm_protected.bc \
  --control-flow-flattening \
  --bogus-code-insertion \
  --hotspot-threshold=medium

clang++ algorithm_protected.bc -o algorithm_protected
```

### Example 3: Multi-File Project

**Project Structure**:
```
myproject/
├── src/
│   ├── main.cpp
│   ├── auth.cpp
│   └── crypto.cpp
└── CMakeLists.txt
```

**CMakeLists.txt**:
```cmake
cmake_minimum_required(VERSION 3.20)
project(MyProject)

set(CMAKE_CXX_STANDARD 17)

# Add sources
add_executable(myapp
    src/main.cpp
    src/auth.cpp
    src/crypto.cpp
)

# Custom target to generate LLVM IR
add_custom_target(myapp_bc
    COMMAND ${CMAKE_CXX_COMPILER} -emit-llvm -c 
        ${CMAKE_SOURCE_DIR}/src/main.cpp -o main.bc
    COMMAND ${CMAKE_CXX_COMPILER} -emit-llvm -c 
        ${CMAKE_SOURCE_DIR}/src/auth.cpp -o auth.bc
    COMMAND ${CMAKE_CXX_COMPILER} -emit-llvm -c 
        ${CMAKE_SOURCE_DIR}/src/crypto.cpp -o crypto.bc
    COMMAND llvm-link main.bc auth.bc crypto.bc -o myapp.bc
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Custom target to protect with Barrier
add_custom_target(myapp_protected
    DEPENDS myapp_bc
    COMMAND barrier myapp.bc -o myapp_protected.bc 
        --all-protections 
        --report=protection_report.json
    COMMAND ${CMAKE_CXX_COMPILER} myapp_protected.bc -o myapp_protected
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)
```

**Build**:
```bash
mkdir build && cd build
cmake ..
make myapp_protected
```

## CI/CD Integration

### GitHub Actions

**.github/workflows/build-protected.yml**:
```yaml
name: Build Protected Binary

on:
  push:
    branches: [ main ]

jobs:
  build:
    runs-on: ubuntu-latest
    
    steps:
    - uses: actions/checkout@v3
    
    - name: Install LLVM
      run: |
        wget https://apt.llvm.org/llvm.sh
        chmod +x llvm.sh
        sudo ./llvm.sh 17
    
    - name: Build Barrier
      run: |
        cd barrier
        mkdir build && cd build
        cmake .. -DLLVM_DIR=/usr/lib/llvm-17/lib/cmake/llvm
        make -j$(nproc)
    
    - name: Compile Application to LLVM IR
      run: |
        clang++-17 -O2 -emit-llvm -c myapp.cpp -o myapp.bc
    
    - name: Protect with Barrier
      run: |
        ./barrier/build/tools/barrier/barrier myapp.bc \
          -o myapp_protected.bc \
          --all-protections \
          --report=report.json
    
    - name: Compile to Executable
      run: |
        clang++-17 myapp_protected.bc -o myapp_protected
    
    - name: Upload Protected Binary
      uses: actions/upload-artifact@v3
      with:
        name: protected-binary
        path: |
          myapp_protected
          report.json
```

### Jenkins Pipeline

**Jenkinsfile**:
```groovy
pipeline {
    agent any
    
    environment {
        LLVM_DIR = '/usr/lib/llvm-17/lib/cmake/llvm'
    }
    
    stages {
        stage('Build Barrier') {
            steps {
                sh '''
                    cd barrier
                    mkdir -p build && cd build
                    cmake .. -DLLVM_DIR=${LLVM_DIR}
                    make -j$(nproc)
                '''
            }
        }
        
        stage('Protect Application') {
            steps {
                sh '''
                    clang++-17 -O2 -emit-llvm -c myapp.cpp -o myapp.bc
                    
                    ./barrier/build/tools/barrier/barrier myapp.bc \
                        -o myapp_protected.bc \
                        --all-protections \
                        --report=report.json
                    
                    clang++-17 myapp_protected.bc -o myapp_protected
                '''
            }
        }
        
        stage('Archive') {
            steps {
                archiveArtifacts artifacts: 'myapp_protected,report.json', 
                                 fingerprint: true
            }
        }
    }
}
```

## Analyzing Results

### Viewing the Report

```bash
# Pretty-print the JSON report
cat protection_report.json | python -m json.tool

# Or use jq
cat protection_report.json | jq .
```

**Example Output**:
```json
{
  "version": "1.0.0",
  "timestamp": "2025-10-15T14:30:00Z",
  "input_file": "myapp.bc",
  "output_file": "myapp_protected.bc",
  "hotspots": [
    {
      "function": "validate_license",
      "complexity_score": 12,
      "centrality_score": 0.85,
      "protections": [
        "ControlFlowFlattening",
        "BogusCodeInsertion"
      ]
    },
    {
      "function": "decrypt_data",
      "complexity_score": 18,
      "centrality_score": 0.72,
      "protections": [
        "ControlFlowFlattening",
        "BogusCodeInsertion"
      ]
    }
  ],
  "statistics": {
    "total_functions": 45,
    "protected_functions": 8,
    "strings_encrypted": 23,
    "hotspots_identified": 8
  }
}
```

### Comparing Binaries

```bash
# Compare sizes
ls -lh myapp myapp_protected

# Compare with objdump (see obfuscated disassembly)
objdump -d myapp > original.asm
objdump -d myapp_protected > protected.asm
diff original.asm protected.asm
```

### Performance Testing

```bash
# Benchmark original
time ./myapp

# Benchmark protected
time ./myapp_protected

# Use valgrind for detailed profiling
valgrind --tool=callgrind ./myapp_protected
```

## Advanced Usage

### Selective Protection

Protect only specific modules:

```bash
# Protect only authentication module
clang++ -emit-llvm -c auth.cpp -o auth.bc
barrier auth.bc -o auth_protected.bc --all-protections

# Link with other unprotected modules
clang++ auth_protected.bc main.cpp utils.cpp -o myapp
```

### Custom Threshold

```bash
# Very aggressive protection
barrier input.bc -o output.bc \
  --all-protections \
  --hotspot-threshold=low \
  --verbose > protection.log
```

### Integration with Existing Build

```bash
# In your Makefile
myapp_protected: myapp.bc
	barrier $< -o $@_protected.bc --all-protections
	$(CXX) $@_protected.bc -o $@

myapp.bc: myapp.cpp
	$(CXX) -emit-llvm -c $< -o $@
```

## Troubleshooting

### Issue: Protected binary crashes

**Solution**: Verify LLVM IR is valid before protection:
```bash
opt -verify myapp.bc
llvm-dis myapp.bc -o myapp.ll  # Inspect IR
```

### Issue: Performance degradation too high

**Solution**: Use selective protection:
```bash
barrier input.bc -o output.bc \
  --bogus-code-insertion \
  --string-encryption \
  --hotspot-threshold=high
```

### Issue: Specific function not being protected

**Solution**: Check the report to see complexity scores, or add keywords:
```cpp
// Rename function to include sensitive keyword
bool auth_validate_license(const char* key) { ... }
```
