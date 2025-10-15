# Barrier - Complete Project Structure

```
Barrier/                                    # Root directory
│
├── 📄 CMakeLists.txt                       # Root build configuration
├── 📄 README.md                            # Main project documentation
├── 📄 LICENSE                              # MIT License
├── 📄 .gitignore                          # Git ignore patterns
├── 📄 CONTRIBUTING.md                      # Contribution guidelines
├── 📄 RELEASE_NOTES.md                     # Version history and roadmap
├── 📄 PROJECT_SUMMARY.md                   # Quick reference guide
│
├── 🚀 quickstart.sh                        # Linux quick build script
├── 🚀 quickstart.bat                       # Windows quick build script
│
├── 📁 include/Barrier/                     # Public API Headers
│   ├── 📁 Analysis/
│   │   └── 📄 HeuristicEngine.h           # Static analysis engine interface
│   ├── 📁 Passes/
│   │   ├── 📄 ControlFlowFlattening.h     # CFF pass interface
│   │   ├── 📄 BogusCodeInsertion.h        # Bogus code pass interface
│   │   └── 📄 StringEncryption.h          # String encryption pass interface
│   └── 📁 Utils/
│       ├── 📄 LLVMUtils.h                 # LLVM helper functions
│       └── 📄 ReportGenerator.h           # JSON report generator
│
├── 📁 lib/                                 # Implementation Files
│   ├── 📄 CMakeLists.txt                  # Library build config
│   ├── 📁 Analysis/
│   │   ├── 📄 CMakeLists.txt              # Analysis library config
│   │   └── 📄 HeuristicEngine.cpp         # Hotspot detection implementation
│   ├── 📁 Passes/
│   │   ├── 📄 CMakeLists.txt              # Passes library config
│   │   ├── 📄 ControlFlowFlattening.cpp   # State machine transformation
│   │   ├── 📄 BogusCodeInsertion.cpp      # Dead code injection
│   │   └── 📄 StringEncryption.cpp        # String obfuscation
│   └── 📁 Utils/
│       ├── 📄 CMakeLists.txt              # Utils library config
│       ├── 📄 LLVMUtils.cpp               # Helper implementations
│       └── 📄 ReportGenerator.cpp         # Report generation logic
│
├── 📁 tools/                               # Command-Line Tools
│   ├── 📄 CMakeLists.txt                  # Tools build config
│   └── 📁 barrier/
│       ├── 📄 CMakeLists.txt              # Main tool config
│       └── 📄 barrier.cpp                 # CLI application entry point
│
├── 📁 test/                                # Test Cases & Examples
│   ├── 📄 CMakeLists.txt                  # Test build config
│   ├── 📄 simple_test.cpp                 # Basic functionality test
│   └── 📁 simple/
│       └── 📄 complex_example.cpp         # Advanced example program
│
├── 📁 docs/                                # Documentation
│   ├── 📄 BUILD.md                        # Detailed build instructions
│   ├── 📄 USAGE.md                        # Usage guide with examples
│   ├── 📄 ARCHITECTURE.md                 # System design document
│   └── 📄 TUTORIAL.md                     # Complete walkthrough
│
└── 📁 scripts/                             # Utility Scripts
    ├── 📄 README.md                       # Scripts documentation
    ├── 🐍 analyze_report.py               # Report analysis tool
    └── 🚀 demo.sh                         # Interactive demonstration

```

## Component Overview

### Core Components

#### 🧠 Heuristic Engine (`lib/Analysis/HeuristicEngine.cpp`)
**Purpose**: Intelligent code analysis to identify protection targets  
**Key Features**:
- Cyclomatic complexity calculation
- Call graph centrality analysis
- Sensitive pattern detection
- Hotspot classification with configurable thresholds

**Lines of Code**: ~300

#### 🔀 Control Flow Flattening (`lib/Passes/ControlFlowFlattening.cpp`)
**Purpose**: Transform natural control flow into state machines  
**Key Features**:
- Basic block enumeration
- Dispatcher creation
- State variable management
- Conditional branch transformation

**Security Impact**: Very High | **Performance Cost**: 20-40%

#### 🎭 Bogus Code Insertion (`lib/Passes/BogusCodeInsertion.cpp`)
**Purpose**: Inject confusing but valid dead code  
**Key Features**:
- Opaque predicate generation
- Bogus basic block creation
- Random computation injection
- CFG validity preservation

**Security Impact**: Medium | **Performance Cost**: <5%

#### 🔐 String Encryption (`lib/Passes/StringEncryption.cpp`)
**Purpose**: Hide constant strings from binary inspection  
**Key Features**:
- Global string scanning
- XOR-based encryption
- Runtime decryption function
- Global constructor injection

**Security Impact**: High | **Performance Cost**: <1%

#### 📊 Report Generator (`lib/Utils/ReportGenerator.cpp`)
**Purpose**: Generate detailed JSON protection reports  
**Key Features**:
- Hotspot documentation
- Protection mapping
- Statistics collection
- Timestamp and metadata

#### 🛠️ LLVM Utilities (`lib/Utils/LLVMUtils.cpp`)
**Purpose**: Common LLVM IR manipulation helpers  
**Key Features**:
- Function filtering
- Opaque predicate creation
- Basic block cloning
- Random value generation

### Tools

#### 💻 Barrier CLI (`tools/barrier/barrier.cpp`)
**Purpose**: Main command-line interface  
**Key Features**:
- Argument parsing
- Pass orchestration
- Report generation
- Verbose logging

**Usage**: `barrier input.bc -o output.bc --all-protections`

### Documentation

| File | Purpose | Audience |
|------|---------|----------|
| `README.md` | Quick start and overview | All users |
| `docs/BUILD.md` | Build instructions | Developers |
| `docs/USAGE.md` | Usage examples | End users |
| `docs/ARCHITECTURE.md` | System design | Contributors |
| `docs/TUTORIAL.md` | Step-by-step guide | New users |
| `CONTRIBUTING.md` | Development guide | Contributors |

### Scripts & Utilities

#### `scripts/analyze_report.py`
**Purpose**: Human-readable report analysis  
**Language**: Python 3  
**Input**: `report.json`  
**Output**: Formatted statistics and recommendations

#### `scripts/demo.sh`
**Purpose**: Interactive demonstration  
**Language**: Bash  
**Actions**: Create, protect, and compare binaries

## Build Artifacts (Generated)

```
build/                                      # CMake build directory
├── lib/
│   ├── libBarrierAnalysis.a               # Static library
│   ├── libBarrierPasses.a                 # Static library
│   └── libBarrierUtils.a                  # Static library
└── tools/barrier/
    └── barrier[.exe]                       # Executable

demo/                                       # Demo script output
├── demo.cpp                                # Source
├── demo.bc                                 # LLVM IR
├── demo_protected.bc                       # Protected IR
├── demo_unprotected                        # Binary
├── demo_protected                          # Binary
└── report.json                             # Report
```

## File Statistics

| Category | Count | Total Lines |
|----------|-------|-------------|
| Headers (.h) | 6 | ~600 |
| Implementation (.cpp) | 7 | ~2,500 |
| CMake files | 6 | ~200 |
| Documentation (.md) | 9 | ~4,000 |
| Scripts | 4 | ~400 |
| **Total** | **32** | **~7,700** |

## Dependencies

### Required
- **LLVM 17+**: Core compiler infrastructure
- **CMake 3.20+**: Build system
- **C++17 Compiler**: GCC 9+, Clang 10+, or MSVC 2019+

### Optional
- **Python 3**: For report analysis scripts
- **Clang**: For compiling test programs to LLVM IR
- **Git**: For version control

## Key Interfaces

### HeuristicEngine API
```cpp
HeuristicEngine engine(module, threshold);
engine.analyze();
auto hotspots = engine.getHotspots();
auto stats = engine.getStatistics();
```

### Pass API (LLVM New PM)
```cpp
ControlFlowFlatteningPass pass;
PreservedAnalyses result = pass.run(function, FAM);
```

### Report Generator API
```cpp
ReportGenerator reporter(inputFile, outputFile);
reporter.addAnalysisResults(engine);
reporter.setStatistics(stats);
reporter.generateReport("report.json");
```

## Development Workflow

```
1. Edit source files in lib/ or include/
2. cd build && cmake --build .
3. Test: ./tools/barrier/barrier test.bc -o out.bc --verbose
4. Iterate
```

## Testing Workflow

```
1. Create test.cpp
2. clang++ -emit-llvm -c test.cpp -o test.bc
3. ./barrier test.bc -o protected.bc --all-protections --report=report.json
4. clang++ protected.bc -o test_protected
5. ./test_protected (verify functionality)
6. python3 scripts/analyze_report.py report.json
```

## Contribution Areas

- 🆕 New obfuscation passes
- ⚡ Performance optimizations
- 📊 Enhanced metrics
- 🧪 Test cases
- 📖 Documentation improvements
- 🐛 Bug fixes

---

**Total Project Size**: ~8,000 lines of code + documentation  
**License**: MIT  
**Language**: C++17  
**Platform**: Cross-platform (Windows, Linux, macOS)
