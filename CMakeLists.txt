cmake_minimum_required(VERSION 3.25)

option(BUILD_TESTING "Build tests" OFF)

if(BUILD_TESTING)
  list(APPEND VCPKG_MANIFEST_FEATURES "tests")
endif()

find_package(cmake-bare REQUIRED PATHS node_modules/cmake-bare)
find_package(cmake-vcpkg REQUIRED PATHS node_modules/cmake-vcpkg)

set(VCPKG_INSTALL_OPTIONS --clean-after-build)

project(qvac-lib-infer-bergamot
  VERSION 0.1.0
  LANGUAGES C CXX)

find_path(VCPKG_INSTALLED_PATH share/qvac-lint-cpp/.clang-format REQUIRED)
configure_file(${VCPKG_INSTALLED_PATH}/share/qvac-lint-cpp/.clang-format
               ${CMAKE_CURRENT_SOURCE_DIR}/.clang-format COPYONLY)
configure_file(${VCPKG_INSTALLED_PATH}/share/qvac-lint-cpp/.clang-tidy
               ${CMAKE_CURRENT_SOURCE_DIR}/.clang-tidy COPYONLY)
configure_file(${VCPKG_INSTALLED_PATH}/share/qvac-lint-cpp/.valgrind.supp
               ${CMAKE_CURRENT_SOURCE_DIR}/.valgrind.supp COPYONLY)
if(EXISTS ${VCPKG_INSTALLED_PATH}/tools/qvac-lint-cpp/hooks/pre-commit)
  configure_file(${VCPKG_INSTALLED_PATH}/tools/qvac-lint-cpp/hooks/pre-commit
                 ${CMAKE_CURRENT_SOURCE_DIR}/.git/hooks/pre-commit COPYONLY)
endif()

# Required for Android builds
if(ANDROID)
  # Use C++17 for Android to avoid std::result_of removal in C++20
  set(CMAKE_CXX_STANDARD 17)
  # Android has pthreads built into Bionic libc, so no separate pthread library needed
  set(CMAKE_THREAD_LIBS_INIT "")
  set(CMAKE_HAVE_THREADS_LIBRARY 1)
  set(CMAKE_USE_WIN32_THREADS_INIT 0)
  set(CMAKE_USE_PTHREADS_INIT 1)
  set(THREADS_PREFER_PTHREAD_FLAG OFF)
else()
  set(CMAKE_CXX_STANDARD 20)
endif()

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

message(STATUS ${CMAKE_CXX_COMPILER_ID})
if(WIN32)
  add_definitions(-DWIN32_LEAN_AND_MEAN -DNOMINMAX -DNOGDI)
endif()

find_path(QVAC_LIB_INFERENCE_ADDON_CPP_INCLUDE_DIRS "qvac-lib-inference-addon-cpp/Addon.hpp")

# Configure bergamot-translator as a static library
set(COMPILE_CUDA OFF CACHE BOOL "Compile GPU version" FORCE)
set(COMPILE_WASM OFF CACHE BOOL "Compile WASM version" FORCE)
set(USE_SENTENCEPIECE ON CACHE BOOL "Download and compile SentencePiece" FORCE)
set(USE_STATIC_LIBS ON CACHE BOOL "Link statically against non-system libs" FORCE)
set(SSPLIT_COMPILE_LIBRARY_ONLY ON CACHE BOOL "Do not compile ssplit tests" FORCE)
set(SSPLIT_USE_INTERNAL_PCRE2 ON CACHE BOOL "Use internal PCRE2 instead of system's" FORCE)
set(COMPILE_LIBRARY_ONLY ON CACHE BOOL "Build only the Marian library and exclude all executables." FORCE)
set(USE_MKL OFF CACHE BOOL "Compile with MKL support" FORCE)
set(COMPILE_TESTS OFF CACHE BOOL "Compile bergamot-tests" FORCE)
set(COMPILE_UNIT_TESTS OFF CACHE BOOL "Compile unit tests" FORCE)
set(GIT_SUBMODULE ON CACHE BOOL "Check submodules during build" FORCE)

# Don't use -march=native for Android cross-compilation
if(ANDROID)
  set(BUILD_ARCH "armv8-a" CACHE STRING "Compile for ARMv8-A architecture" FORCE)
endif()

# Add bergamot-translator
add_subdirectory(third-party/bergamot-translator EXCLUDE_FROM_ALL)

add_bare_module(qvac-lib-infer-bergamot EXPORTS)

target_sources(
  ${qvac-lib-infer-bergamot}
  PRIVATE
    ${PROJECT_SOURCE_DIR}/addon/src/addon/Addon.cpp
    ${PROJECT_SOURCE_DIR}/addon/src/js-interface/binding.cpp
    ${PROJECT_SOURCE_DIR}/addon/src/js-interface/qvac-lib-infer-bergamot.cpp
    ${PROJECT_SOURCE_DIR}/addon/src/model-interface/TranslationModel.cpp
    ${PROJECT_SOURCE_DIR}/addon/src/model-interface/bergamot.cpp
)

target_include_directories(
  ${qvac-lib-infer-bergamot}
  PRIVATE
    ${PROJECT_SOURCE_DIR}/addon/src
    ${QVAC_LIB_INFERENCE_ADDON_CPP_INCLUDE_DIRS}
    ${PROJECT_SOURCE_DIR}/third-party/bergamot-translator/src
    ${PROJECT_SOURCE_DIR}/third-party/bergamot-translator
)

target_compile_definitions(
  ${qvac-lib-infer-bergamot}
  PRIVATE
    JS_LOGGER
)

target_link_libraries(
  ${qvac-lib-infer-bergamot}
  PRIVATE
    bergamot-translator
)

if(WIN32)
  target_link_libraries(
    ${qvac-lib-infer-bergamot}
    PRIVATE
      msvcrt.lib
  )
endif()

if(BUILD_TESTING)
  enable_testing()
  add_subdirectory(addon/tests)
endif()
