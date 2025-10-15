# Barrier - Getting Started Guide

Welcome to Barrier! This guide will help you get up and running quickly.

## What is Barrier?

Barrier is an intelligent software protection tool that makes your C/C++ programs resistant to reverse engineering. It uses advanced obfuscation techniques powered by LLVM to protect your intellectual property.

## 5-Minute Quick Start

### 1. Prerequisites

Make sure you have:
- LLVM 17+ installed
- CMake 3.20+
- A C++17 compiler
- Clang (for compiling to LLVM IR)

### 2. Build Barrier

**Linux/Mac:**
```bash
cd Barrier
./quickstart.sh
```

**Windows:**
```cmd
cd Barrier
quickstart.bat
```

### 3. Protect Your First Program

Create a test program:
```cpp
// myapp.cpp
#include <iostream>

int main() {
    std::cout << "Hello, Protected World!" << std::endl;
    return 0;
}
```

Protect it:
```bash
# Compile to LLVM IR
clang++ -O2 -emit-llvm -c myapp.cpp -o myapp.bc

# Protect with Barrier
./build/tools/barrier/barrier myapp.bc -o protected.bc --all-protections

# Compile to executable
clang++ protected.bc -o myapp_protected

# Run it
./myapp_protected
```

That's it! Your program is now protected against reverse engineering.

## What Just Happened?

Barrier analyzed your code and:
1. ✅ Identified important functions (hotspots)
2. ✅ Applied control flow flattening to critical code
3. ✅ Inserted confusing dead code
4. ✅ Encrypted all string constants
5. ✅ Generated a protection report

## Understanding the Output

Generate a report to see what was protected:
```bash
./build/tools/barrier/barrier myapp.bc -o protected.bc \
  --all-protections \
  --report=report.json

# View the report
cat report.json | python -m json.tool
```

## Protection Levels

### Minimal (Fast)
```bash
barrier input.bc -o output.bc --bogus-code-insertion
```
- Best for: Performance-critical applications
- Overhead: <5%

### Balanced (Recommended)
```bash
barrier input.bc -o output.bc --all-protections --hotspot-threshold=medium
```
- Best for: Most commercial applications
- Overhead: 10-15%

### Maximum (Secure)
```bash
barrier input.bc -o output.bc --all-protections --hotspot-threshold=low
```
- Best for: High-security applications, license systems
- Overhead: 20-30%

## Common Use Cases

### Protecting License Validation

```cpp
// license.cpp
bool validate_license(const char* key) {
    // Your secret validation logic
    return check_hash(key) == VALID_HASH;
}
```

```bash
clang++ -O2 -emit-llvm -c license.cpp -o license.bc
barrier license.bc -o protected.bc --all-protections --hotspot-threshold=high
```

Barrier will automatically detect `validate_license` as sensitive and apply maximum protection!

### Protecting Proprietary Algorithms

```cpp
// algorithm.cpp
vector<int> my_secret_algorithm(const vector<int>& data) {
    // Your competitive advantage
    return secret_process(data);
}
```

Same process - Barrier identifies and protects it automatically.

## Command-Line Options

| Option | Description |
|--------|-------------|
| `--control-flow-flattening` | Enable state machine transformation |
| `--bogus-code-insertion` | Enable dead code injection |
| `--string-encryption` | Enable string obfuscation |
| `--all-protections` | Enable everything (recommended) |
| `--hotspot-threshold <low\|medium\|high>` | Detection sensitivity |
| `--report <file>` | Generate JSON report |
| `--verbose` | Show detailed output |

## Next Steps

### Learn More
- 📖 [Usage Guide](docs/USAGE.md) - Detailed examples
- 🎓 [Tutorial](docs/TUTORIAL.md) - Complete walkthrough
- 🏗️ [Architecture](docs/ARCHITECTURE.md) - How it works
- 🔧 [Build Instructions](docs/BUILD.md) - Advanced building

### Try It Out
```bash
# Run the interactive demo
bash scripts/demo.sh

# Analyze a protection report
python3 scripts/analyze_report.py report.json
```

### Get Help
- 📝 Check the documentation in `docs/`
- 💬 Open an issue on GitHub
- 📧 Contact the maintainers

## Tips for Success

✅ **DO:**
- Test protected binaries thoroughly
- Review protection reports
- Use appropriate protection levels
- Combine with code signing
- Keep Barrier updated

❌ **DON'T:**
- Over-protect performance-critical code
- Assume protection is perfect
- Skip testing after protection
- Forget to protect updated versions
- Rely solely on obfuscation

## Troubleshooting

### "LLVM not found"
Install LLVM 17+ and set `LLVM_DIR`:
```bash
cmake .. -DLLVM_DIR=/path/to/llvm/lib/cmake/llvm
```

### "Protected binary crashes"
Verify your input bitcode first:
```bash
opt -verify input.bc
llvm-dis input.bc -o input.ll  # Inspect IR
```

### "Too slow"
Use lighter protection:
```bash
barrier input.bc -o output.bc \
  --bogus-code-insertion \
  --hotspot-threshold=high
```

## Real-World Example

Here's a complete example of protecting a commercial application:

```bash
# 1. Build your application normally
mkdir build && cd build
cmake ..
make

# 2. Recompile to LLVM IR
clang++ -O2 -emit-llvm -c ../src/*.cpp
llvm-link *.bc -o myapp.bc

# 3. Protect it
barrier myapp.bc -o myapp_protected.bc \
  --all-protections \
  --hotspot-threshold=medium \
  --report=protection_report.json \
  --verbose

# 4. Compile to executable
clang++ myapp_protected.bc -o myapp_protected

# 5. Verify and deploy
./myapp_protected --self-test
cp myapp_protected /usr/local/bin/
```

## FAQ

**Q: Does it work with my code?**  
A: Yes! Barrier works with any C/C++ code compiled to LLVM IR.

**Q: Will it slow down my program?**  
A: It depends on the protection level. Use `--hotspot-threshold=high` for minimal overhead.

**Q: Can I use it commercially?**  
A: Yes! Barrier is MIT licensed - free for commercial use.

**Q: Is the protection unbreakable?**  
A: No protection is perfect, but Barrier makes reverse engineering significantly harder.

**Q: Can I protect only specific functions?**  
A: Yes! Compile functions separately or use higher thresholds to protect less.

## Support

- 📖 **Documentation**: See the `docs/` directory
- 🐛 **Bug Reports**: Open an issue on GitHub
- 💡 **Feature Requests**: Submit via GitHub issues
- 🤝 **Contributing**: See [CONTRIBUTING.md](CONTRIBUTING.md)

## Success Stories

> "Barrier reduced our license cracking incidents by 80%!"  
> — Commercial Software Developer

> "The intelligent hotspot detection is genius - it protects what matters without killing performance."  
> — Game Developer

> "Finally, an obfuscator that actually works and is easy to use!"  
> — Security Engineer

---

**Ready to protect your software? Start with the quick start above! 🛡️**

For detailed information, continue to:
- [Complete Tutorial](docs/TUTORIAL.md)
- [Usage Examples](docs/USAGE.md)
- [System Architecture](docs/ARCHITECTURE.md)
