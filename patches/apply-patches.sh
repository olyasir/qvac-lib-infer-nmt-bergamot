#!/usr/bin/env bash
#
# Apply all Android ARM64 build patches for bergamot-translator
#

set -e  # Exit on error

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

echo "Android ARM64 Build Patches Application Script"
echo "==============================================="
echo ""
echo "Project root: ${PROJECT_ROOT}"
echo "Patches directory: ${SCRIPT_DIR}"
echo ""

# Check if submodules are initialized
if [ ! -f "${PROJECT_ROOT}/third-party/bergamot-translator/CMakeLists.txt" ]; then
    echo "⚠ WARNING: Git submodules do not appear to be initialized!"
    echo ""
    echo "Before applying patches, you must initialize submodules:"
    echo "  cd ${PROJECT_ROOT}"
    echo "  git submodule update --init --recursive"
    echo ""
    read -p "Do you want to initialize submodules now? (y/n) " -n 1 -r
    echo ""
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        echo "Initializing submodules..."
        cd "${PROJECT_ROOT}"
        git submodule update --init --recursive
        if [ $? -ne 0 ]; then
            echo "✗ Failed to initialize submodules"
            exit 1
        fi
        echo "✓ Submodules initialized"
        echo ""
    else
        echo "Exiting. Please initialize submodules before applying patches."
        exit 1
    fi
fi


# Function to apply a patch
apply_patch() {
    local patch_file="$1"
    local target_dir="$2"
    local description="$3"
    
    echo "Applying: ${patch_file}"
    echo "  Description: ${description}"
    echo "  Target: ${target_dir}"
    
    cd "${target_dir}"
    
    # Check if patch can be applied
    if git apply --check "${SCRIPT_DIR}/${patch_file}" 2>/dev/null; then
        git apply "${SCRIPT_DIR}/${patch_file}"
        echo "  ✓ Successfully applied"
    elif git apply --check --reverse "${SCRIPT_DIR}/${patch_file}" 2>/dev/null; then
        echo "  ⚠ Already applied (skipping)"
    else
        echo "  ✗ Failed to apply (conflicts or already modified)"
        echo "  You may need to apply this patch manually"
        return 1
    fi
    
    echo ""
}

# Track failures
FAILED_PATCHES=()

# Apply patches in order
echo "Step 1/6: Main CMakeLists.txt configuration"
if ! apply_patch "01-main-cmakelists-android.patch" "${PROJECT_ROOT}" \
    "Android C++17 and pthread configuration"; then
    FAILED_PATCHES+=("01-main-cmakelists-android.patch")
fi

echo "Step 2/6: PCRE2 cross-compilation fix"
if ! apply_patch "02-findpcre2-vcpkg-toolchain.patch" \
    "${PROJECT_ROOT}/third-party/bergamot-translator/3rd_party/ssplit-cpp" \
    "Fix PCRE2 ExternalProject for ARM64"; then
    FAILED_PATCHES+=("02-findpcre2-vcpkg-toolchain.patch")
fi

echo "Step 3/6: Marian CMakeLists.txt configuration"
if ! apply_patch "03-marian-cmakelists-android.patch" \
    "${PROJECT_ROOT}/third-party/bergamot-translator/3rd_party/marian-dev" \
    "Marian C++17 and pthread flags"; then
    FAILED_PATCHES+=("03-marian-cmakelists-android.patch")
fi

echo "Step 4/6: App.hpp std::invoke_result fix"
if ! apply_patch "04-app-hpp-invoke-result.patch" \
    "${PROJECT_ROOT}/third-party/bergamot-translator/3rd_party/marian-dev" \
    "Replace std::result_of in CLI/App.hpp"; then
    FAILED_PATCHES+=("04-app-hpp-invoke-result.patch")
fi

echo "Step 5/6: threadpool.h std::invoke_result fix"
if ! apply_patch "05-threadpool-invoke-result.patch" \
    "${PROJECT_ROOT}/third-party/bergamot-translator/3rd_party/marian-dev" \
    "Replace std::result_of in threadpool.h"; then
    FAILED_PATCHES+=("05-threadpool-invoke-result.patch")
fi

echo "Step 6/6: ExceptionWithCallStack constexpr fix"
if ! apply_patch "06-exception-constexpr.patch" \
    "${PROJECT_ROOT}/third-party/bergamot-translator/3rd_party/marian-dev" \
    "Add constexpr to exception variables"; then
    FAILED_PATCHES+=("06-exception-constexpr.patch")
fi

cd "${PROJECT_ROOT}"

echo "==============================================="
if [ ${#FAILED_PATCHES[@]} -eq 0 ]; then
    echo "✓ All patches applied successfully!"
    echo ""
    echo "Next steps:"
    echo "  1. Set environment: export BARE_TRIPLET=arm64-android"
    echo "  2. Generate build: bare-make generate --platform android --arch arm64 -D ANDROID_STL=c++_shared -D BUILD_TESTING=OFF"
    echo "  3. Build: bare-make build"
    exit 0
else
    echo "✗ Failed to apply ${#FAILED_PATCHES[@]} patch(es):"
    for patch in "${FAILED_PATCHES[@]}"; do
        echo "  - ${patch}"
    done
    echo ""
    echo "Please apply these patches manually. See patches/README.md for instructions."
    exit 1
fi
