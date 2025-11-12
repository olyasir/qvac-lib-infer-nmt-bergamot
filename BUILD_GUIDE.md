# Build Guide for qvac-lib-infer-bergamot

## Overview

This addon wraps the bergamot-translator library for use in Bare/Node.js applications. It statically compiles bergamot-translator and all its dependencies into a single native addon.

## Project Structure

The project follows the same architecture as qvac-lib-infer-nmtcpp:

```
bergamot_addon/
├── addon/
│   └── src/
│       ├── addon/              # Addon template instantiation
│       │   ├── Addon.hpp       # Header defining the Addon type
│       │   └── Addon.cpp       # Template specializations
│       ├── js-interface/       # N-API JavaScript bindings
│       │   ├── binding.cpp     # Module exports
│       │   ├── qvac-lib-infer-bergamot.hpp
│       │   └── qvac-lib-infer-bergamot.cpp
│       └── model-interface/    # Bergamot wrapper
│           ├── bergamot.hpp    # C-style interface
│           ├── bergamot.cpp    # Bergamot C++ wrapper
│           ├── TranslationModel.hpp
│           └── TranslationModel.cpp
├── bergamot-translator/        # Submodule (bergamot library)
├── CMakeLists.txt              # Main build configuration
├── package.json                # NPM package definition
├── vcpkg.json                  # C++ dependencies
└── vcpkg-configuration.json    # vcpkg registry configuration
```

## Build Process

### 1. Initialize Submodules

The bergamot-translator is included as a git submodule:

```bash
git submodule update --init --recursive
```

### 2. Install Node.js Dependencies

```bash
npm install
```

This will install:
- cmake-bare: Bare-specific CMake integration
- cmake-vcpkg: vcpkg package manager integration
- Development tools (brittle, standard)

### 3. Build for Linux

```bash
npm run build
# or
./build.sh
```

This will:
1. Run cmake-vcpkg to install C++ dependencies (qvac-lib-inference-addon-cpp, qvac-lint-cpp)
2. Configure bergamot-translator with static linking
3. Build bergamot-translator as a static library
4. Compile the addon linking against bergamot-translator
5. Install the addon to the `prebuilds/` directory

### 4. Build for Android

TBD - Will require:
- Android NDK setup
- Platform-specific CMake toolchain
- Cross-compilation configuration

## Key CMake Configurations

The CMakeLists.txt configures bergamot-translator for static linking:

```cmake
set(COMPILE_CUDA OFF CACHE BOOL "Compile GPU version" FORCE)
set(USE_SENTENCEPIECE ON CACHE BOOL "Download and compile SentencePiece" FORCE)
set(USE_STATIC_LIBS ON CACHE BOOL "Link statically against non-system libs" FORCE)
set(COMPILE_LIBRARY_ONLY ON CACHE BOOL "Build only the Marian library" FORCE)
set(USE_MKL OFF CACHE BOOL "Compile with MKL support" FORCE)
set(COMPILE_TESTS OFF CACHE BOOL "Compile bergamot-tests" FORCE)
```

## Dependencies

### C++ Dependencies (via vcpkg)

- **qvac-lib-inference-addon-cpp**: Base template for inference addons
- **qvac-lint-cpp**: Code formatting and linting tools

### Bergamot Dependencies (managed internally)

- **marian-dev**: Neural machine translation framework
- **ssplit-cpp**: Sentence splitting library
- **sentencepiece**: Tokenization library

## Testing

### C++ Level Tests

```bash
npm run test:cpp:build  # Build with tests enabled
npm run test:cpp:run    # Run C++ tests
npm run test:cpp        # Build and run
```

### JavaScript Tests

```bash
npm test
```

## Platform Support

### Current Status

- ✅ Linux x64 (in progress)
- ⏳ Android (planned)
- ⏳ macOS (planned)
- ⏳ Windows (planned)
- ⏳ iOS (planned)

### Platform-Specific Notes

**Linux:**
- Default target, uses system compilers
- Supports CPU inference
- GPU support TBD

**Android:**
- Requires NDK r25 or newer
- Cross-compilation setup
- Static linking of all dependencies

**macOS/iOS:**
- Universal binaries (arm64 + x86_64)
- Deployment target: macOS 11.0+

**Windows:**
- MSVC 2019+ required
- Static linking of MSVC runtime

## Troubleshooting

### Common Issues

1. **Submodule not initialized**
   ```bash
   git submodule update --init --recursive
   ```

2. **vcpkg registry not accessible**
   - Check network connectivity
   - Verify vcpkg-configuration.json has correct registry URLs

3. **Missing dependencies**
   ```bash
   npm install
   ```

4. **Build failures**
   - Check CMake version (3.25+)
   - Verify C++20 compiler support
   - Review CMakeLists.txt for platform-specific issues

## Next Steps

1. ✅ Create project structure
2. ✅ Set up CMake build system
3. ✅ Create C++ wrapper for bergamot
4. ⏳ Test C++ compilation
5. ⏳ Implement proper model configuration
6. ⏳ Add comprehensive error handling
7. ⏳ Write unit tests
8. ⏳ Add Android build support
9. ⏳ Generate prebuilds for all platforms

## Development Workflow

1. Make changes to C++ code
2. Build: `npm run build`
3. Test C++: `npm run test:cpp`
4. Test JS: `npm test`
5. Format code: `npm run lint:fix`

## References

- [bergamot-translator](https://github.com/browsermt/bergamot-translator)
- [qvac-lib-infer-nmtcpp](../addons_folders/nmt_addon/qvac-lib-infer-nmtcpp)
- [cmake-bare](https://github.com/tetherto/cmake-bare)
