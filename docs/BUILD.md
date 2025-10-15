# Build Instructions

## Prerequisites

Before building Barrier, ensure you have:

1. **LLVM 17 or higher** installed and configured
2. **CMake 3.20 or higher**
3. **C++17 compatible compiler** (GCC 9+, Clang 10+, MSVC 2019+)
4. **Git** (for cloning)

## Installing LLVM

### Windows

Download pre-built LLVM binaries from https://github.com/llvm/llvm-project/releases

Or build from source:
```cmd
git clone https://github.com/llvm/llvm-project.git
cd llvm-project
mkdir build && cd build
cmake -G "Visual Studio 17 2022" -A x64 ^
  -DLLVM_ENABLE_PROJECTS="clang" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_INSTALL_PREFIX=C:\LLVM ^
  ..\llvm
cmake --build . --config Release
cmake --install . --config Release
```

### Linux

Ubuntu/Debian:
```bash
wget https://apt.llvm.org/llvm.sh
chmod +x llvm.sh
sudo ./llvm.sh 17
```

Or build from source:
```bash
git clone https://github.com/llvm/llvm-project.git
cd llvm-project
mkdir build && cd build
cmake -G "Unix Makefiles" \
  -DLLVM_ENABLE_PROJECTS="clang" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr/local \
  ../llvm
make -j$(nproc)
sudo make install
```

## Building Barrier

### Windows (Visual Studio)

```cmd
cd Barrier
mkdir build
cd build

# Configure (adjust LLVM_DIR to your installation)
cmake .. -G "Visual Studio 17 2022" -A x64 ^
  -DLLVM_DIR="C:\LLVM\lib\cmake\llvm"

# Build
cmake --build . --config Release

# Install (optional)
cmake --install . --prefix="C:\Program Files\Barrier"
```

### Windows (Ninja)

```cmd
# Use Visual Studio Developer Command Prompt
cd Barrier
mkdir build
cd build

cmake .. -G "Ninja" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DLLVM_DIR="C:\LLVM\lib\cmake\llvm"

ninja

# Run
.\tools\barrier\Release\barrier.exe --help
```

### Linux

```bash
cd Barrier
mkdir build
cd build

# Configure
cmake .. \
  -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_DIR=/usr/local/lib/cmake/llvm

# Build
make -j$(nproc)

# Install (optional)
sudo make install

# Run
./tools/barrier/barrier --help
```

## Testing the Build

### Create a test program

```cpp
// test.cpp
#include <iostream>

int secret_function(int x) {
    if (x > 10) return x * 2;
    else return x + 5;
}

int main() {
    std::cout << secret_function(15) << std::endl;
    return 0;
}
```

### Compile to LLVM IR

```bash
# Using Clang
clang++ -emit-llvm -S test.cpp -o test.ll

# Or generate bitcode directly
clang++ -emit-llvm -c test.cpp -o test.bc
```

### Apply Barrier

```bash
# Windows
.\barrier.exe test.bc -o test_protected.bc --all-protections --report=report.json

# Linux
./barrier test.bc -o test_protected.bc --all-protections --report=report.json
```

### Compile protected code to executable

```bash
clang++ test_protected.bc -o test_protected
./test_protected
```

## Troubleshooting

### LLVM Not Found

If CMake cannot find LLVM:
```bash
cmake .. -DLLVM_DIR=/path/to/llvm/lib/cmake/llvm
```

Common LLVM locations:
- Windows: `C:\Program Files\LLVM\lib\cmake\llvm`
- Linux: `/usr/lib/llvm-17/lib/cmake/llvm` or `/usr/local/lib/cmake/llvm`
- macOS: `/usr/local/opt/llvm/lib/cmake/llvm`

### Build Errors

1. **Missing C++17 support**: Update your compiler
2. **LLVM version mismatch**: Ensure LLVM 17+ is installed
3. **CMake version too old**: Update to CMake 3.20+

### Runtime Errors

If the protected binary crashes:
1. Check that input bitcode is valid: `llvm-dis input.bc`
2. Verify LLVM IR: `opt -verify input.bc`
3. Run with verbose output: `barrier input.bc -o output.bc --verbose`

## Development Build

For development with debug symbols:

```bash
cmake .. \
  -DCMAKE_BUILD_TYPE=Debug \
  -DLLVM_DIR=/usr/local/lib/cmake/llvm

make -j$(nproc)
```

## IDE Setup

### Visual Studio Code

Install the C/C++ and CMake Tools extensions, then:

1. Open the Barrier folder in VS Code
2. Press `Ctrl+Shift+P` and select "CMake: Configure"
3. Select your kit (compiler)
4. Press `F7` to build

### CLion

1. Open the Barrier folder
2. CLion will automatically detect CMakeLists.txt
3. Set LLVM_DIR in Settings → Build → CMake → CMake options
4. Build with `Ctrl+F9`

## Next Steps

After building successfully:
1. Read the main [README.md](../README.md) for usage instructions
2. Check out example programs in `test/simple/`
3. Try different protection levels and analyze the results
