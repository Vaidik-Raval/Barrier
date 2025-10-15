# Contributing to Barrier

Thank you for your interest in contributing to Barrier! This document provides guidelines and information for contributors.

## Code of Conduct

- Be respectful and constructive
- Welcome newcomers and help them learn
- Focus on what is best for the project and community

## How to Contribute

### Reporting Bugs

When filing a bug report, please include:

1. **Version**: Barrier version and LLVM version
2. **Platform**: OS, compiler, and architecture
3. **Steps to Reproduce**: Minimal example that demonstrates the issue
4. **Expected vs Actual**: What you expected and what actually happened
5. **Logs**: Any error messages or verbose output

**Example Bug Report**:
```
Title: Control Flow Flattening crashes on switch statements

Environment:
- Barrier: 1.0.0
- LLVM: 17.0.6
- OS: Ubuntu 22.04
- Compiler: Clang 17

Steps to Reproduce:
1. Create test.cpp with switch statement (attached)
2. Compile: clang++ -emit-llvm -c test.cpp -o test.bc
3. Run: barrier test.bc -o out.bc --control-flow-flattening
4. Observe crash

Expected: Protected bitcode generated
Actual: Segmentation fault

Log: (attach verbose output)
```

### Suggesting Features

For feature requests:

1. **Use Case**: Describe the problem you're trying to solve
2. **Proposed Solution**: Your idea for implementation
3. **Alternatives**: Other approaches you've considered
4. **Impact**: Who would benefit and how

### Pull Requests

1. **Fork** the repository
2. **Create a branch**: `git checkout -b feature/my-feature`
3. **Make changes**: Follow coding standards
4. **Test**: Ensure all tests pass
5. **Commit**: Write clear commit messages
6. **Push**: `git push origin feature/my-feature`
7. **Open PR**: Describe your changes

## Development Setup

### Prerequisites

- LLVM 17+ with development headers
- CMake 3.20+
- C++17 compiler
- Git

### Building for Development

```bash
git clone https://github.com/your-repo/barrier.git
cd barrier
mkdir build && cd build

# Debug build
cmake .. \
  -DCMAKE_BUILD_TYPE=Debug \
  -DLLVM_DIR=/usr/lib/llvm-17/lib/cmake/llvm

make -j$(nproc)
```

### Running Tests

```bash
cd build
ctest --output-on-failure
```

### Code Style

We follow the LLVM coding standards:

**Formatting**:
```bash
# Format all changed files
clang-format -i lib/**/*.cpp include/**/*.h
```

**Naming Conventions**:
- Classes: `PascalCase` (e.g., `HeuristicEngine`)
- Functions: `camelCase` (e.g., `analyzeFunction`)
- Variables: `camelCase` (e.g., `complexityScore`)
- Constants: `PascalCase` (e.g., `DefaultThreshold`)
- Namespaces: `lowercase` (e.g., `barrier::analysis`)

**Example**:
```cpp
namespace barrier {
namespace passes {

class MyNewPass : public llvm::PassInfoMixin<MyNewPass> {
public:
    llvm::PreservedAnalyses run(llvm::Function &F, 
                                 llvm::FunctionAnalysisManager &AM);
    
private:
    bool processBasicBlock(llvm::BasicBlock *BB);
    unsigned computeMetric(llvm::Instruction *I);
};

} // namespace passes
} // namespace barrier
```

## Project Structure

```
Barrier/
├── include/Barrier/      # Public headers
│   ├── Analysis/         # Analysis components
│   ├── Passes/           # Obfuscation passes
│   └── Utils/            # Utilities
├── lib/                  # Implementations
│   ├── Analysis/
│   ├── Passes/
│   └── Utils/
├── tools/barrier/        # CLI application
├── test/                 # Tests
├── docs/                 # Documentation
└── CMakeLists.txt
```

## Adding a New Obfuscation Pass

### 1. Create Header

`include/Barrier/Passes/MyNewPass.h`:
```cpp
#ifndef BARRIER_PASSES_MYNEWPASS_H
#define BARRIER_PASSES_MYNEWPASS_H

#include "llvm/IR/PassManager.h"

namespace barrier {
namespace passes {

class MyNewPass : public llvm::PassInfoMixin<MyNewPass> {
public:
    llvm::PreservedAnalyses run(llvm::Function &F, 
                                 llvm::FunctionAnalysisManager &AM);
    static bool isRequired() { return true; }

private:
    bool transform(llvm::Function &F);
};

} // namespace passes
} // namespace barrier

#endif
```

### 2. Implement Pass

`lib/Passes/MyNewPass.cpp`:
```cpp
#include "Barrier/Passes/MyNewPass.h"
#include "Barrier/Utils/LLVMUtils.h"
#include "llvm/IR/IRBuilder.h"

using namespace llvm;
using namespace barrier::passes;

PreservedAnalyses MyNewPass::run(Function &F, FunctionAnalysisManager &AM) {
    if (!barrier::utils::shouldObfuscate(&F)) {
        return PreservedAnalyses::all();
    }
    
    if (transform(F)) {
        return PreservedAnalyses::none();
    }
    
    return PreservedAnalyses::all();
}

bool MyNewPass::transform(Function &F) {
    // Implement your transformation here
    bool Modified = false;
    
    for (BasicBlock &BB : F) {
        for (Instruction &I : BB) {
            // Transform instructions
            Modified = true;
        }
    }
    
    return Modified;
}
```

### 3. Update CMakeLists.txt

`lib/Passes/CMakeLists.txt`:
```cmake
add_library(BarrierPasses
    ControlFlowFlattening.cpp
    BogusCodeInsertion.cpp
    StringEncryption.cpp
    MyNewPass.cpp  # Add your pass
)
```

### 4. Register in CLI

`tools/barrier/barrier.cpp`:
```cpp
#include "Barrier/Passes/MyNewPass.h"

// Add command-line option
static cl::opt<bool> EnableMyPass("my-new-pass",
    cl::desc("Enable My New Pass"),
    cl::init(false));

// In main():
if (EnableMyPass || EnableAll) {
    if (Verbose) outs() << "Enabling My New Pass\n";
    FPM.addPass(passes::MyNewPass());
}
```

### 5. Document

Add to `README.md` and create docs page if complex.

### 6. Test

Create test in `test/`:
```cpp
// test/test_mynewpass.cpp
#include <iostream>

int test_function(int x) {
    return x * 2 + 1;
}

int main() {
    std::cout << test_function(5) << std::endl;
    return 0;
}
```

Test manually:
```bash
clang++ -emit-llvm -c test/test_mynewpass.cpp -o test.bc
./barrier test.bc -o test_protected.bc --my-new-pass --verbose
clang++ test_protected.bc -o test_protected
./test_protected
```

## Testing Guidelines

### Unit Tests

(Future enhancement - we'll use Google Test)

```cpp
TEST(MyNewPassTest, BasicTransformation) {
    LLVMContext Context;
    Module M("test", Context);
    
    // Create test function
    FunctionType *FT = FunctionType::get(
        Type::getInt32Ty(Context), false);
    Function *F = Function::Create(
        FT, Function::ExternalLinkage, "test", &M);
    
    // Run pass
    MyNewPass Pass;
    FunctionAnalysisManager FAM;
    Pass.run(*F, FAM);
    
    // Verify transformation
    EXPECT_TRUE(/* check conditions */);
}
```

### Integration Tests

Test with real programs:

```bash
# Create test program
cat > test.cpp << EOF
int main() {
    int x = 10;
    if (x > 5) return 1;
    return 0;
}
EOF

# Test
clang++ -emit-llvm -c test.cpp -o test.bc
./barrier test.bc -o test_out.bc --all-protections
clang++ test_out.bc -o test_out
./test_out
echo $?  # Should be 1
```

## Documentation

### Code Comments

```cpp
/// Brief description of what the function does
///
/// Detailed explanation if needed. Can span multiple lines.
///
/// \param F The function to process
/// \param Threshold The threshold value (0.0 - 1.0)
/// \return True if function was modified
bool processFunction(Function *F, double Threshold);
```

### API Documentation

Update relevant docs:
- `README.md`: User-facing features
- `docs/ARCHITECTURE.md`: Internal design
- `docs/USAGE.md`: Usage examples

## Review Process

### What We Look For

1. **Correctness**: Does it work as intended?
2. **Performance**: No unnecessary overhead
3. **Code Quality**: Follows style guide, well-documented
4. **Tests**: Includes tests for new functionality
5. **Documentation**: Updated as needed

### Review Timeline

- Initial review: Within 1 week
- Follow-up: As needed based on feedback
- Merge: When approved by maintainers

## Communication

- **Issues**: For bugs, features, questions
- **Discussions**: For general topics
- **Pull Requests**: For code contributions

## License

By contributing, you agree that your contributions will be licensed under the same license as the project.

## Questions?

Feel free to open an issue with the "question" label!
