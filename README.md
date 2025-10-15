# Barrier - Intelligent Software Protection System

## Overview

Barrier is an advanced command-line application that provides robust, multi-layered security for C/C++ software by leveraging the LLVM compiler infrastructure. It intelligently hardens executables against reverse engineering, intellectual property theft, and piracy.

## Key Features

### Intelligent Heuristic Engine
- **Phase 1: Static Code Analysis** - Identifies critical "hotspots" in your code
  - Cyclomatic Complexity analysis
  - Call Graph Centrality detection
  - Sensitive Pattern recognition
  
- **Phase 2: Profile-Guided Obfuscation** - Applies targeted protections
  - Strong protections on high-value targets
  - Lighter protections on standard code
  - Optimized performance with maximum security

### Obfuscation Techniques

1. **Control Flow Flattening**
   - Dismantles natural program structure
   - Reconstructs logic as state machines
   - Makes code extremely difficult to analyze

2. **Bogus Code Insertion**
   - Injects valid but non-functional code
   - Confuses automated analysis tools
   - Increases reverse engineering complexity

3. **String Encryption**
   - Encrypts all constant strings at compile-time
   - Runtime decryption on-demand
   - Hides sensitive information from binary inspection

## Requirements

- LLVM 17 or higher
- CMake 3.20 or higher
- C++17 compatible compiler
- Windows or Linux operating system

## Building from Source

```bash
# Clone the repository
git clone <repository-url>
cd Barrier

# Create build directory
mkdir build
cd build

# Configure with CMake
cmake .. -DLLVM_DIR=/path/to/llvm/lib/cmake/llvm

# Build
cmake --build . --config Release

# Install (optional)
cmake --install .
```

## Usage

### Basic Usage

```bash
barrier input.bc -o protected.bc
```

### Advanced Options

```bash
barrier input.bc -o protected.bc \
  --control-flow-flattening \
  --bogus-code-insertion \
  --string-encryption \
  --hotspot-threshold=high \
  --report=protection_report.json
```

### Command-Line Options

- `-o, --output <file>` - Output file path
- `--control-flow-flattening` - Enable control flow flattening
- `--bogus-code-insertion` - Enable bogus code insertion
- `--string-encryption` - Enable string encryption
- `--hotspot-threshold <low|medium|high>` - Sensitivity for hotspot detection
- `--report <file>` - Generate detailed JSON report
- `--help` - Display help message
- `--version` - Display version information

## Integration with Build Pipelines

### CMake Integration

```cmake
add_custom_command(
    TARGET myapp POST_BUILD
    COMMAND barrier $<TARGET_FILE:myapp> -o $<TARGET_FILE:myapp>.protected
    COMMENT "Protecting binary with Barrier"
)
```

### CI/CD Integration

```yaml
# Example GitHub Actions workflow
- name: Protect Binary
  run: |
    barrier build/myapp.bc -o build/myapp_protected.bc \
      --all-protections \
      --report=protection_report.json
```

## Architecture

```
Barrier/
├── include/           # Public headers
│   └── Barrier/
│       ├── Analysis/  # Heuristic analysis components
│       ├── Passes/    # Obfuscation passes
│       └── Utils/     # Utility functions
├── lib/               # Implementation
│   ├── Analysis/      # Heuristic engine implementation
│   ├── Passes/        # LLVM passes
│   └── Utils/         # Utilities
├── tools/             # CLI tools
│   └── barrier/       # Main driver application
└── test/              # Test cases
    ├── simple/        # Simple test programs
    └── reports/       # Expected outputs
```

## Output Report

Barrier generates a detailed JSON report with:
- List of identified hotspots
- Applied obfuscation techniques per function
- Performance impact metrics
- Security coverage statistics

Example report structure:
```json
{
  "version": "1.0.0",
  "timestamp": "2025-10-15T12:00:00Z",
  "input_file": "program.bc",
  "output_file": "program_protected.bc",
  "hotspots": [
    {
      "function": "validate_license",
      "complexity_score": 42,
      "centrality_score": 0.85,
      "protections": ["ControlFlowFlattening", "StringEncryption"]
    }
  ],
  "statistics": {
    "total_functions": 150,
    "protected_functions": 45,
    "strings_encrypted": 87
  }
}
```

## Security Considerations

- Barrier provides defense-in-depth against reverse engineering
- No protection is absolute; combine with other security measures
- Performance overhead varies based on applied techniques
- Test thoroughly before deploying to production

## License

Copyright (c) 2025 Barrier Project

## Contributing

Contributions are welcome! Please read CONTRIBUTING.md for guidelines.

## Support

For issues, questions, or feature requests, please open an issue on GitHub.
