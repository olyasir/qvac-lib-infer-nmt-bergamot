# Android ARM64 Build Patches for bergamot-translator

This directory contains patches required to build bergamot-translator for Android ARM64 (aarch64) using Android NDK 27.2.12479018.

## Patches Overview

### 01-main-cmakelists-android.patch
**File**: `CMakeLists.txt`  
**Purpose**: Configures main project for Android builds with C++17 and pthread settings.

**Changes**:
- Sets C++17 for Android (vs C++20 for other platforms) to support std::invoke_result
- Configures pthread detection for Android's Bionic libc (which has built-in pthread support)
- Sets ARMv8-A architecture for proper ARM64 compilation

### 02-findpcre2-vcpkg-toolchain.patch
**File**: `third-party/bergamot-translator/3rd_party/ssplit-cpp/cmake/FindPCRE2.cmake`  
**Purpose**: **CRITICAL FIX** - Ensures PCRE2 is compiled for ARM64 instead of x86_64.

**Changes**:
- Passes VCPKG_CMAKE_TOOLCHAIN_FILE to ExternalProject for correct cross-compilation
- Uses CMAKE_ARGS instead of CONFIGURE_COMMAND for proper toolchain file propagation
- This was the root cause of "wrong ELF class: ELFCLASS64" linker errors

### 03-marian-cmakelists-android.patch
**File**: `third-party/bergamot-translator/3rd_party/marian-dev/CMakeLists.txt`  
**Purpose**: Configures marian-dev for Android builds.

**Changes**:
- Sets C++17 standard for Android builds
- Removes -pthread flag from compiler flags (not needed on Android)

### 04-app-hpp-invoke-result.patch
**File**: `third-party/bergamot-translator/3rd_party/marian-dev/src/3rd_party/CLI/App.hpp`  
**Purpose**: Fixes std::result_of deprecation in C++17.

**Changes**:
- Replaces std::result_of with std::invoke_result (2 occurrences)

### 05-threadpool-invoke-result.patch
**File**: `third-party/bergamot-translator/3rd_party/marian-dev/src/3rd_party/threadpool.h`  
**Purpose**: Fixes std::result_of deprecation in C++17.

**Changes**:
- Replaces std::result_of with std::invoke_result (3 occurrences)

### 06-exception-constexpr.patch
**File**: `third-party/bergamot-translator/3rd_party/marian-dev/src/3rd_party/ExceptionWithCallStack.cpp`  
**Purpose**: Fixes non-constexpr variable initialization.

**Changes**:
- Adds constexpr to MAX_NUM_FRAMES and MAX_FUNCNAME_SIZE

## How to Apply Patches

### Automatic Application (Recommended)
```bash
cd /home/olya/claude_folders/bergamot_addon
./patches/apply-patches.sh
```

### Manual Application
```bash
cd /home/olya/claude_folders/bergamot_addon

# Apply main CMakeLists.txt
git apply patches/01-main-cmakelists-android.patch

# Apply FindPCRE2.cmake
cd third-party/bergamot-translator/3rd_party/ssplit-cpp
git apply /home/olya/claude_folders/bergamot_addon/patches/02-findpcre2-vcpkg-toolchain.patch
cd /home/olya/claude_folders/bergamot_addon

# Apply marian-dev patches
cd third-party/bergamot-translator/3rd_party/marian-dev
git apply /home/olya/claude_folders/bergamot_addon/patches/03-marian-cmakelists-android.patch
git apply /home/olya/claude_folders/bergamot_addon/patches/04-app-hpp-invoke-result.patch
git apply /home/olya/claude_folders/bergamot_addon/patches/05-threadpool-invoke-result.patch
git apply /home/olya/claude_folders/bergamot_addon/patches/06-exception-constexpr.patch
cd /home/olya/claude_folders/bergamot_addon
```

## Complete Build Process

### Step 1: Initialize Submodules

**IMPORTANT**: Before applying patches or building, you must initialize git submodules:

```bash
cd /home/olya/claude_folders/bergamot_addon

# Initialize and update all submodules recursively
git submodule update --init --recursive
```

This will clone bergamot-translator and all its nested submodules (marian-dev, ssplit-cpp, etc.).

### Step 2: Apply Patches

After submodules are initialized, apply the Android ARM64 patches:

```bash
# Automatic (recommended)
./patches/apply-patches.sh

# OR manual (see "Manual Application" section above)
```

### Step 3: Build

```bash
# Set environment
export BARE_TRIPLET=arm64-android

# Generate build files
bare-make generate --platform android --arch arm64 -D ANDROID_STL=c++_shared -D BUILD_TESTING=OFF

# Build
bare-make build
```

### Complete Build from Scratch

For a fresh build including submodule initialization:

```bash
cd /home/olya/claude_folders/bergamot_addon

# 1. Initialize submodules
git submodule update --init --recursive

# 2. Apply patches
./patches/apply-patches.sh

# 3. Build
export BARE_TRIPLET=arm64-android
bare-make generate --platform android --arch arm64 -D ANDROID_STL=c++_shared -D BUILD_TESTING=OFF
bare-make build
```

## Build Requirements

- Android NDK 27.2.12479018 (or 26.1.10909125)
- CMake 3.25+
- vcpkg (configured via cmake-vcpkg)
- bare-make build system

## Technical Background

### Why These Patches Are Needed

1. **C++17 for Android**: NDK 27 removed std::result_of which was deprecated in C++17. bergamot-translator's dependencies use std::result_of, requiring either C++17 with std::invoke_result or staying on older NDK versions.

2. **pthread Configuration**: Android's Bionic libc has pthread built-in, so CMake needs explicit configuration to avoid looking for libpthread.

3. **PCRE2 Cross-Compilation**: vcpkg uses a wrapper toolchain that ExternalProject doesn't automatically propagate. Must explicitly pass VCPKG_CMAKE_TOOLCHAIN_FILE.

4. **std::result_of → std::invoke_result**: Required for C++17+ compatibility with modern compilers.

## Troubleshooting

If patches fail to apply:
- Ensure you're in the correct directory
- Check that the files haven't been modified already
- Use `git apply --reverse` to unapply patches if needed

If build fails:
- Verify NDK path is correct
- Check that BARE_TRIPLET is set to arm64-android
- Clean build directory: `rm -rf build`
- Regenerate and rebuild

## Success Verification

Successful build will produce:
- Binary: `build/qvac__translation-bergamot@0.bare`
- Type: ELF 64-bit LSB shared object, ARM aarch64
- Size: ~12 MB

Verify with:
```bash
file build/qvac__translation-bergamot@0.bare
```

Expected output:
```
build/qvac__translation-bergamot@0.bare: ELF 64-bit LSB shared object, ARM aarch64, version 1 (SYSV), dynamically linked, with debug_info, not stripped
```
