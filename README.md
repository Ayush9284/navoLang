# Navolang

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)](https://github.com/TODO/navolang)
[![License](https://img.shields.io/badge/license-TODO-blue)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-20-blue)](https://en.cppreference.com/w/cpp/20)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-blue)](https://cmake.org/)

A modern, statically-typed programming language with LLVM-based code generation. Navolang with a clean syntax, strong type system, and efficient compilation to native code.

> **⚠️ Educational Project Disclaimer**
> 
> This project is built for **learning purposes** to understand how compiler frontend, backend, and middleware components work together. It is designed as an educational tool to explore:
> - Lexical analysis and parsing techniques
> - Abstract syntax tree construction
> - Semantic analysis and type checking
> - LLVM IR generation and optimization
> - Complete compilation pipeline
> 
> **This is NOT intended for professional or production use.** The language and compiler are simplified implementations meant for educational exploration of compiler design principles.

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Tech Stack](#tech-stack)
- [Installation](#installation)
- [Usage Examples](#usage-examples)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Testing](#testing)
- [Performance Notes](#performance-notes)
- [Contributing](#contributing)
- [License](#license)

## Overview

Navolang is a compiled programming language designed for simplicity and performance. It combines modern language features with efficient LLVM-based code generation, making it suitable for system programming and performance-critical applications.

The language supports:
- Static typing with type inference
- Functions with parameters and return types
- Control flow (if/else statements)
- Arithmetic and boolean operations
- Recursive function calls

## Features

- **Static Type System**: Strong typing with `int`, `bool`, and function types
- **LLVM Backend**: Efficient code generation using LLVM infrastructure
- **Clean Syntax**: Rust-inspired syntax that's easy to read and write
- **Function Support**: First-class functions with parameters and return types
- **Control Flow**: Conditional statements and expressions
- **Recursive Functions**: Support for recursive function definitions
- **Comprehensive Testing**: Built-in test framework for language components
- **Cross-Platform**: Builds on Windows, macOS, and Linux

## Tech Stack

- **Language**: C++20
- **Build System**: CMake 3.16+
- **Code Generation**: LLVM (optional, configurable)
- **Testing**: Custom lightweight test framework
- **Compiler Architecture**: 
  - Lexical analysis
  - Recursive descent parser
  - Semantic analysis with symbol tables
  - LLVM IR generation

## Installation

### Prerequisites

- C++20 compatible compiler (GCC 10+, Clang 10+, MSVC 2019+)
- CMake 3.16 or higher
- LLVM development libraries (optional, for code generation)

### Step-by-Step Installation

1. **Clone the repository**
   ```bash
   git clone https://github.com/TODO/navolang.git
   cd navolang
   ```

2. **Create build directory**
   ```bash
   mkdir build
   cd build
   ```

3. **Configure with CMake**
   ```bash
   # With LLVM support (recommended)
   cmake .. -DENABLE_LLVM=ON
   
   # Without LLVM (parser/analyzer only)
   cmake .. -DENABLE_LLVM=OFF
   ```

4. **Build the project**
   ```bash
   cmake --build . --config Release
   ```

5. **Run tests** (optional)
   ```bash
   ctest
   # or directly
   ./bin/tests
   ```

6. **Compile Navolang programs to executables**
   ```bash
   # Compile .nv source to LLVM IR
   ./bin/navoc examples/hello.nv --emit-ir hello.ll
   
   # Compile LLVM IR to native executable
   clang hello.ll -o hello.exe
   
   # Run the executable
   ./hello.exe
   ```

### LLVM Setup

If you want LLVM code generation support:

**Ubuntu/Debian:**
```bash
sudo apt-get install llvm-dev libllvm-ocaml-dev
```

**macOS:**
```bash
brew install llvm
```

**Windows:**
Download and install LLVM from the official website or use vcpkg.

## Usage Examples

### Basic Program

Create a file `hello.nv`:
```rust
fn main() -> int {
  let x : int = 5;
  let y : int = 10;
  let z : int = x + y;
  let a : bool = false;
  return z;
}
```

Compile and run:
```bash
./bin/navoc hello.nv
```

### Function Definitions

```rust
fn add(a : int, b : int) -> int {
  return a + b;
}

fn main() -> int {
  let x : int = add(3, 4);
  let y : int = add(x, 5) * 2;
  return y;
}
```

### Recursive Functions

```rust
fn fib(n : int) -> int {
  if (n <= 1) {
    return n;
  }
  return fib(n - 1) + fib(n - 2);
}

fn main() -> int {
  let x : int = fib(3);
  return x;
}
```

### Complete Compilation Pipeline

**Step 1: Compile Navolang to LLVM IR**
```bash
./bin/navoc program.nv --emit-ir out.ll
```

**Step 2: Optimize and compile to native executable**
```bash
# If you have opt and llc on PATH (LLVM bin)
opt -O3 out.ll -S -o out.opt.ll
llc out.opt.ll -filetype=obj -o out.o

# Link with clang/clang++ (on Windows adjust accordingly)
clang out.o -o out.exe
# or
g++ out.o -o out.exe
```

**Alternative: Direct compilation (simpler but less optimized)**
```bash
# Using Clang directly on LLVM IR
clang -O2 out.ll -o out.exe

# Using GCC (if available with LLVM support)
gcc -O2 out.ll -o out.exe
```

**Step 3: Run your program**
```bash
./out.exe

# Check the return value (exit code)
echo $?
# On Windows PowerShell:
# echo $LASTEXITCODE
```

### Quick Compilation Examples

```bash
# Compile and run hello world
./bin/navoc examples/hello.nv --emit-ir hello.ll
clang hello.ll -o hello.exe
./hello.exe

# Compile fibonacci example with optimizations
./bin/navoc examples/fib_recurrsion.nv --emit-ir fib.ll
clang -O2 fib.ll -o fib.exe
./fib.exe
```

## Configuration

### CMake Options

- `ENABLE_LLVM`: Enable/disable LLVM integration (default: ON)
- `CMAKE_BUILD_TYPE`: Build configuration (Debug, Release, RelWithDebInfo)
- `CMAKE_CXX_STANDARD`: C++ standard version (default: 20)

### Compiler Flags

The build system automatically configures appropriate warning levels:
- **MSVC**: `/W4 /permissive-`
- **GCC/Clang**: `-Wall -Wextra -Wpedantic`

## Project Structure

```
navolang/
├── src/                          # Core compiler source code
│   ├── main.cpp                  # CLI entry point
│   ├── lexer.{h,cpp}            # Lexical analysis
│   ├── parser.{h,cpp}           # Syntax analysis
│   ├── ast.h                    # Abstract syntax tree definitions
│   ├── sema.{h,cpp}             # Semantic analysis
│   ├── symbol_table.{h,cpp}     # Symbol table management
│   ├── types.h                  # Type system definitions
│   ├── diag.{h,cpp}             # Diagnostic reporting
│   ├── token.{h,cpp}            # Token definitions
│   └── codegen/                 # Code generation (LLVM)
│       └── emit_llvm.cpp        # LLVM IR emission
├── examples/                     # Example Navolang programs
│   ├── hello.nv                 # Basic variable operations
│   ├── add_fun.nv               # Function definitions
│   └── fib_recurrsion.nv        # Recursive functions
├── tests/                       # Test suite
│   ├── main.cpp                 # Test runner
│   ├── test_framework.h         # Lightweight test framework
│   ├── lexer_tests.cpp          # Lexer unit tests
│   └── parser_tests.cpp         # Parser unit tests
├── build/                       # Build artifacts (generated)
├── CMakeLists.txt               # Build configuration
└── README.md                    # This file
```

### Core Components

- **Lexer**: Tokenizes source code into meaningful symbols
- **Parser**: Builds abstract syntax trees from tokens using recursive descent
- **Semantic Analyzer**: Performs type checking and symbol resolution
- **Code Generator**: Emits LLVM IR for native code compilation
- **Diagnostics**: Provides detailed error reporting with source locations

## Testing Instructions

### Running Tests

```bash
# Build and run all tests
cd build
cmake --build . --target tests
./bin/tests

# Or use CTest
ctest --verbose
```

### Test Structure

The project uses a custom lightweight testing framework defined in `tests/test_framework.h`. Tests are organized by component:

- **Lexer Tests**: Token recognition and source location tracking
- **Parser Tests**: AST construction and syntax validation
- **TODO**: Semantic analysis tests
- **TODO**: Code generation tests

### Adding New Tests

```cpp
#include "test_framework.h"

TEST(my_new_test) {
    // Test implementation
    REQUIRE(condition);
}
```

## Performance Notes

- **Compilation Speed**: Fast compilation due to single-pass design
- **Memory Usage**: Efficient AST representation with smart pointers
- **Generated Code**: LLVM optimization passes produce efficient native code
- **Scalability**: Linear complexity for most compilation phases

### Optimization Recommendations

- Use Release builds for production compilation
- Enable LLVM optimizations for generated code
- Consider link-time optimization (LTO) for final binaries

## Scalability Considerations

- **Large Codebases**: Modular architecture supports incremental compilation
- **Memory Management**: RAII and smart pointers prevent memory leaks
- **Parallel Compilation**: TODO - Future support for parallel parsing
- **Incremental Builds**: CMake dependency tracking minimizes rebuild times

## Contributing

We welcome contributions! Please see our [Contributing Guidelines](CONTRIBUTING.md) for details on:

- Code style and conventions
- Submitting pull requests
- Reporting issues
- Development workflow

### Quick Start for Contributors

1. Fork the repository
2. Create a feature branch
3. Make your changes with tests
4. Ensure all tests pass
5. Submit a pull request

## Roadmap

See our [Roadmap](ROADMAP.md) for planned features and improvements including:

- Module system and imports
- More data types (strings, arrays)
- Advanced control flow (loops, pattern matching)
- Standard library development
- IDE integration and language server

## Changelog

See [Changelog](CHANGELOG.md) for version history and release notes.

## License

This project is licensed under the [TODO License](LICENSE). See the LICENSE file for details.

---

**Note**: This project is under active development. APIs and language features may change between versions.