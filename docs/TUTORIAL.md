# Barrier Tutorial: Complete Walkthrough

This tutorial will guide you through using Barrier to protect a real application from reverse engineering.

## Table of Contents
1. [Scenario: Protecting a License Manager](#scenario)
2. [Step-by-Step Protection](#step-by-step)
3. [Analyzing the Results](#analyzing-results)
4. [Advanced Topics](#advanced-topics)

## Scenario: Protecting a License Manager

We'll create a simple license manager for a commercial application and use Barrier to protect it.

### The Application

**license_manager.cpp**:
```cpp
#include <iostream>
#include <string>
#include <cstring>
#include <cstdint>

// Sensitive: License validation algorithm
bool validateLicense(const std::string& licenseKey) {
    if (licenseKey.length() != 16) {
        return false;
    }
    
    // Proprietary hash algorithm
    uint32_t hash = 0x12345678;
    for (char c : licenseKey) {
        hash = (hash << 5) + hash + static_cast<uint32_t>(c);
        hash ^= 0x9E3779B9;
    }
    
    // Check against valid hash
    const uint32_t VALID_HASH = 0xABCDEF01;
    return hash == VALID_HASH;
}

// Sensitive: Check trial period
bool isTrialValid() {
    // In real app, would check dates
    const char* expiryDate = "2025-12-31";
    // ... complex date validation ...
    return true;
}

// Less sensitive: Feature flags
int getFeatureLevel(const std::string& license) {
    if (!validateLicense(license)) {
        return 0; // No features
    }
    
    // Check license type
    char type = license[0];
    if (type == 'P') return 3;      // Professional
    else if (type == 'S') return 2; // Standard
    else return 1;                  // Basic
}

// Main application
int main(int argc, char** argv) {
    std::cout << "=== My Protected Application ===" << std::endl;
    
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <license-key>" << std::endl;
        return 1;
    }
    
    std::string licenseKey = argv[1];
    
    // Validate license
    if (!validateLicense(licenseKey)) {
        // Check if trial is valid
        if (isTrialValid()) {
            std::cout << "Running in TRIAL mode" << std::endl;
            // Limited functionality
        } else {
            std::cerr << "Error: Invalid license and trial expired" << std::endl;
            return 1;
        }
    } else {
        int level = getFeatureLevel(licenseKey);
        std::cout << "Licensed: Feature Level " << level << std::endl;
    }
    
    // Run application
    std::cout << "Application running..." << std::endl;
    
    return 0;
}
```

### Why This Needs Protection

Without protection, attackers could:
1. **Extract the validation algorithm**: Understand `validateLicense()` logic
2. **Find the valid hash**: Locate `0xABCDEF01` constant
3. **Bypass checks**: Patch the license check to always return true
4. **Generate keys**: Create a keygen based on the hash algorithm

## Step-by-Step Protection

### Step 1: Analyze Unprotected Binary

First, let's see what an attacker would see:

```bash
# Compile normally
g++ -O2 license_manager.cpp -o license_manager_unprotected

# View strings (attacker's first step)
strings license_manager_unprotected | grep -i license
```

**Output**:
```
Invalid license and trial expired
<license-key>
Usage: %s <license-key>
```

Strings are visible! Also, with a disassembler (IDA Pro, Ghidra):
- The hash algorithm is visible
- The constant `0xABCDEF01` is easy to find
- Control flow is easy to follow

### Step 2: Compile to LLVM IR

```bash
# Compile to LLVM bitcode
clang++ -O2 -emit-llvm -c license_manager.cpp -o license_manager.bc

# Optional: View human-readable IR
llvm-dis license_manager.bc -o license_manager.ll
```

### Step 3: Run Barrier with Analysis

```bash
# Run with verbose output and generate report
barrier license_manager.bc \
  -o license_manager_protected.bc \
  --all-protections \
  --hotspot-threshold=medium \
  --report=protection_report.json \
  --verbose
```

**Expected Output**:
```
=== Phase 1: Heuristic Analysis ===
Loading input file: license_manager.bc
Module loaded successfully
Functions: 8

Total functions analyzed: 8
Hotspots identified: 3
Average complexity: 5.2
Sensitive functions: 3

=== Phase 2: Applying Protections ===
Enabling String Encryption
Applying Control Flow Flattening to hotspot: validateLicense
Applying Bogus Code Insertion to hotspot: validateLicense
Applying Control Flow Flattening to hotspot: isTrialValid
Applying Bogus Code Insertion to hotspot: isTrialValid
Applying Bogus Code Insertion to: getFeatureLevel
Applying Bogus Code Insertion to: main

=== Phase 3: Generating Report ===
Report generated: protection_report.json

=== Writing Protected Binary ===
Output file: license_manager_protected.bc

=== Protection Complete ===
Successfully protected: license_manager_protected.bc
Hotspots protected: 3
Total functions: 8
```

### Step 4: Examine the Report

```bash
cat protection_report.json | python -m json.tool
```

**Report Content**:
```json
{
  "version": "1.0.0",
  "timestamp": "2025-10-15T10:30:00Z",
  "input_file": "license_manager.bc",
  "output_file": "license_manager_protected.bc",
  "hotspots": [
    {
      "function": "validateLicense",
      "complexity_score": 8,
      "centrality_score": 0.75,
      "protections": [
        "ControlFlowFlattening",
        "BogusCodeInsertion"
      ]
    },
    {
      "function": "isTrialValid",
      "complexity_score": 6,
      "centrality_score": 0.45,
      "protections": [
        "ControlFlowFlattening",
        "BogusCodeInsertion"
      ]
    },
    {
      "function": "getFeatureLevel",
      "complexity_score": 4,
      "centrality_score": 0.60,
      "protections": [
        "BogusCodeInsertion"
      ]
    }
  ],
  "statistics": {
    "total_functions": 8,
    "protected_functions": 3,
    "strings_encrypted": 1,
    "hotspots_identified": 3
  }
}
```

### Step 5: Compile Protected Binary

```bash
# Compile to native executable
clang++ license_manager_protected.bc -o license_manager_protected

# Test it works
./license_manager_protected "P123456789ABCDEF"
```

### Step 6: Verify Protection

```bash
# Check strings
strings license_manager_protected | grep -i license
# Strings should be encrypted/hidden!

# Compare binary sizes
ls -lh license_manager_unprotected license_manager_protected
# Protected version will be larger due to added code

# Disassemble and compare
objdump -d license_manager_unprotected > unprotected.asm
objdump -d license_manager_protected > protected.asm
diff unprotected.asm protected.asm | head -50
# You'll see completely different structure!
```

## Analyzing the Results

### Control Flow Changes

**Before (simplified):**
```assembly
validateLicense:
    cmp     length, 16
    jne     .fail
    mov     hash, 0x12345678
.loop:
    ; hash calculation
    ...
    cmp     hash, 0xABCDEF01
    je      .success
.fail:
    mov     eax, 0
    ret
.success:
    mov     eax, 1
    ret
```

**After (conceptual):**
```assembly
validateLicense:
    mov     state, 0
.dispatcher:
    cmp     state, 0
    je      .case0
    cmp     state, 1
    je      .case1
    cmp     state, 2
    je      .case2
    ; ... many more cases
    jmp     .dispatcher
    
.case0:
    ; Obfuscated check
    mov     eax, [opaque_var]
    mul     eax
    and     eax, 1
    jz      .real_case0
    ; bogus code
    mov     ebx, random_value
    xor     ebx, 0xFF
.real_case0:
    ; length check (hidden in state machine)
    ; ...
    mov     state, 7  ; next state
    jmp     .dispatcher

.case1:
    ; More obfuscated logic
    ; ...
```

### Performance Impact

```bash
# Benchmark unprotected
time ./license_manager_unprotected "P123456789ABCDEF"
# Example: 0.002s

# Benchmark protected
time ./license_manager_protected "P123456789ABCDEF"
# Example: 0.005s (2.5x slower, but still negligible for this app)
```

### Security Improvement

| Attack Vector | Unprotected | Protected | 
|---------------|-------------|-----------|
| String extraction | Easy | Difficult |
| Find validation logic | Easy | Very Hard |
| Locate constants | Easy | Very Hard |
| Understand control flow | Easy | Extremely Hard |
| Automated decompilation | Clean output | Garbled output |
| Patching | Easy | Hard |

## Advanced Topics

### Selective Protection

Protect only the most critical function:

```bash
# Extract just the validation function
# (In practice, you'd do this at source level)

# Compile separately
clang++ -O2 -emit-llvm -c -DONLY_VALIDATION validation.cpp -o validation.bc

# Protect aggressively
barrier validation.bc -o validation_protected.bc \
  --control-flow-flattening \
  --bogus-code-insertion \
  --string-encryption \
  --hotspot-threshold=low

# Link with unprotected code
clang++ validation_protected.bc main.cpp utils.cpp -o app
```

### Custom Protection Levels

**Scenario 1: Performance-Critical Server**
```bash
barrier app.bc -o app_protected.bc \
  --bogus-code-insertion \
  --string-encryption \
  --hotspot-threshold=high
  
# Result: <5% overhead, basic protection
```

**Scenario 2: License Manager (This Tutorial)**
```bash
barrier app.bc -o app_protected.bc \
  --all-protections \
  --hotspot-threshold=medium
  
# Result: ~10-15% overhead, strong protection on critical parts
```

**Scenario 3: High-Value Algorithm**
```bash
barrier app.bc -o app_protected.bc \
  --control-flow-flattening \
  --bogus-code-insertion \
  --string-encryption \
  --hotspot-threshold=low
  
# Result: ~20-30% overhead, maximum protection
```

### Iterative Protection

Sometimes you want to protect multiple times:

```bash
# First pass: Basic obfuscation
barrier app.bc -o app_pass1.bc --bogus-code-insertion

# Second pass: Strong obfuscation on top
barrier app_pass1.bc -o app_protected.bc --control-flow-flattening

# This creates layered protection (experimental)
```

### Integration with CMake

**CMakeLists.txt**:
```cmake
# Add custom command to protect the binary
add_custom_command(
    TARGET myapp POST_BUILD
    COMMAND clang++ -emit-llvm -c $<TARGET_FILE:myapp> -o myapp.bc
    COMMAND barrier myapp.bc -o myapp_protected.bc 
            --all-protections 
            --report=${CMAKE_BINARY_DIR}/protection_report.json
    COMMAND clang++ myapp_protected.bc -o myapp_protected
    COMMENT "Protecting binary with Barrier"
)

# Install protected version
install(PROGRAMS ${CMAKE_BINARY_DIR}/myapp_protected 
        DESTINATION bin)
```

## Best Practices

### DO:
✅ Protect license validation logic  
✅ Protect proprietary algorithms  
✅ Encrypt sensitive strings  
✅ Test protected binaries thoroughly  
✅ Generate and review protection reports  
✅ Combine with code signing  
✅ Use appropriate threshold levels  

### DON'T:
❌ Rely solely on obfuscation for security  
❌ Protect performance-critical inner loops unnecessarily  
❌ Skip testing after protection  
❌ Assume protection is permanent  
❌ Forget to protect updated versions  
❌ Ignore the performance impact  

## Troubleshooting

### Protected Binary Crashes

**Symptom**: Segmentation fault or unexpected behavior

**Solutions**:
1. Verify input bitcode: `opt -verify app.bc`
2. Check LLVM IR: `llvm-dis app.bc -o app.ll`
3. Try with fewer protections
4. Enable verbose output to see what's being transformed

### Strings Still Visible

**Symptom**: Sensitive strings appear in `strings` output

**Cause**: C++ std::string constants may not be fully encrypted

**Solution**:
```cpp
// Instead of:
std::string msg = "Invalid License";

// Use:
const char* getErrorMessage() {
    static const char msg[] = "Invalid License";
    return msg;
}
```

### Performance Too Slow

**Symptom**: Application runs noticeably slower

**Solutions**:
1. Use `--hotspot-threshold=high` (protect fewer functions)
2. Disable control flow flattening for some functions
3. Profile and identify bottlenecks
4. Selectively protect only critical paths

## Conclusion

You've now learned:
- How to identify code that needs protection
- How to use Barrier to apply intelligent obfuscation
- How to analyze and verify protection effectiveness
- Advanced techniques for different scenarios
- Best practices and troubleshooting

Barrier provides a strong foundation for protecting your intellectual property. Remember: security is layered, and obfuscation is just one component of a comprehensive protection strategy.

## Next Steps

1. Read `docs/ARCHITECTURE.md` to understand internals
2. Experiment with different protection levels
3. Integrate Barrier into your build pipeline
4. Consider contributing new obfuscation passes!
