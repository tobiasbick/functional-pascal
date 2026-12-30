# [Documentation](docs/pascal/program-structure/build/build-source.md#build-configuration)

# Build the C11 snapshot, native compiler and SDK.
cmake_minimum_required(VERSION 3.20)
if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
endif()
project(fpas LANGUAGES C)

if(CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "FPAS requires a native build because the bootstrap runs the tools it builds.")
endif()
include(cmake/native-target.cmake)
fpas_select_native_target("${CMAKE_SYSTEM_NAME}" "${CMAKE_SYSTEM_PROCESSOR}")
if(FPAS_TARGET_OS STREQUAL "windows" AND NOT MSVC)
    message(FATAL_ERROR "The Windows native emitter requires the MSVC x64 toolchain.")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_C_BYTE_ORDER STREQUAL "LITTLE_ENDIAN")
    message(FATAL_ERROR "FPAS requires a little-endian target with 64-bit pointers.")
endif()

option(BUILD_TESTING "Register the bootstrap and distribution tests" ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(WIN32 AND MSVC)
    if(NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    if(NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
        set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "Embedded")
    endif()
endif()

include(CheckCSourceCompiles)
include(CheckSymbolExists)
if(FPAS_TARGET_CRT STREQUAL "glibc")
    check_symbol_exists(__GLIBC__ "features.h" FPAS_HAS_GLIBC)
    if(NOT FPAS_HAS_GLIBC)
        message(FATAL_ERROR "The Linux FPAS bootstrap requires glibc.")
    endif()
endif()
find_package(Threads REQUIRED)
check_c_source_compiles([[
    #include <limits.h>
    #include <stdint.h>
    _Static_assert(CHAR_BIT == 8, "FPAS requires eight-bit bytes");
    _Static_assert(sizeof(uint32_t) == 4 && sizeof(uint64_t) == 8,
                   "FPAS requires exact-width integer types");
    int main(void) { return 0; }
]] FPAS_C11_TARGET)
if(NOT FPAS_C11_TARGET)
    message(FATAL_ERROR "FPAS requires C11 with eight-bit bytes and 32- and 64-bit integer types.")
endif()

include(cmake/cui.cmake)

set(FPAS_BOOTSTRAP_DIR "${CMAKE_CURRENT_BINARY_DIR}/runtime/$<CONFIG>")

set(FPAS_COMPILER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/fpas.fpas")
# Keep the checkout path out of the compiler's stack traces.
set(FPAS_COMPILER_PROJECT "src/fpas/compiler/fpas.fpasproj")
set(FPAS_STD_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/std")
set(FPAS_THIRD_PARTY_LICENSES ${FPAS_CUI_LICENSES})
file(GLOB_RECURSE FPAS_COMPILER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/compiler/*.fpas"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/compiler/*.fpasm")
file(GLOB FPAS_COMPILER_PROJECTS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/*.fpasproj")
file(GLOB_RECURSE FPAS_STD_SOURCES CONFIGURE_DEPENDS
    "${FPAS_STD_SOURCE}/*.fpas"
    "${FPAS_STD_SOURCE}/*.fpasm"
    "${FPAS_STD_SOURCE}/*.fpasproj"
    "${FPAS_STD_SOURCE}/*.workspace")
set(FPAS_COMPILER "${CMAKE_CURRENT_SOURCE_DIR}/bin/fpas${CMAKE_EXECUTABLE_SUFFIX}")
set(FPAS_RUNTIME_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/runtime")
file(GLOB_RECURSE FPAS_RUNTIME_SOURCES CONFIGURE_DEPENDS
    "${FPAS_RUNTIME_ROOT}/*.fpas")
include(cmake/build/imports.cmake)
fpas_standard_dependencies(FPAS_RUNTIME_STD ${FPAS_RUNTIME_SOURCES})
fpas_standard_dependencies(FPAS_COMPILER_STD "${FPAS_COMPILER_SOURCE}" ${FPAS_COMPILER_SOURCES})

set(FPAS_COMPILER_EXECUTABLE "${FPAS_BOOTSTRAP_DIR}/fpas${CMAKE_EXECUTABLE_SUFFIX}")
set(FPAS_RUNTIME_ARCHIVE "${FPAS_BOOTSTRAP_DIR}/runtime/${FPAS_TARGET_OS}-${FPAS_TARGET_ARCH}.fpar")
set(FPAS_GUIDES
    projects=program-structure/projects/projects.md
    fpasm=agents/fpasm.md
    testing=program-structure/cli/testing.md
    terminal-testing=program-structure/cli/terminal-testing.md
    gui=std/ui/gui/first-app.md
    gui-testing=std/ui/gui/testing.md
    tui=std/ui/tui/first-app.md
    mvu=std/ui/mvu.md
    patterns=agents/patterns.md
    common-errors=agents/common-errors.md)
include(cmake/native.cmake)
add_custom_target(fpas-host DEPENDS cui "${FPAS_COMPILER_EXECUTABLE}")
file(GENERATE OUTPUT "${FPAS_BOOTSTRAP_DIR}/sdk.cmake" CONTENT
"set(CUI_LIBRARY [==[$<TARGET_FILE:cui>]==])
set(THIRD_PARTY_LICENSES [==[${FPAS_THIRD_PARTY_LICENSES}]==])
set(GUIDES [==[${FPAS_GUIDES}]==])
")
add_custom_target(fpas ALL
    COMMAND "${CMAKE_COMMAND}" "-DCOMPILER=${FPAS_COMPILER_EXECUTABLE}"
        "-DOUTPUT=${FPAS_COMPILER}"
        "-DRUNTIME_ARCHIVE=${FPAS_RUNTIME_ARCHIVE}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/bootstrap.cmake"
    DEPENDS fpas-host "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.md" ${FPAS_THIRD_PARTY_LICENSES}
    COMMENT "Publishing the bootstrapped FPAS compiler"
    VERBATIM)

if(BUILD_TESTING)
    enable_testing()
    add_test(NAME distribution.package-contents COMMAND "${CMAKE_COMMAND}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/bootstrap/package.cmake")
    foreach(artifact IN ITEMS runtime compiler)
        add_test(NAME distribution.reject-${artifact}-mismatch COMMAND "${CMAKE_COMMAND}"
            "-DARTIFACT=${artifact}" "-DCOMPILER=${FPAS_COMPILER_EXECUTABLE}"
            "-DARCHIVE=${FPAS_RUNTIME_ARCHIVE}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/bootstrap/distribution.cmake")
    endforeach()
    if(MSVC)
        add_compile_options(/W4)
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -Wpedantic)
    endif()
    add_executable(fpas-snapshot-test tests/bootstrap/snapshot.c)
    target_include_directories(fpas-snapshot-test PRIVATE src/snapshot/support)
    add_test(NAME bootstrap.scalar-and-vector-operations COMMAND fpas-snapshot-test)
    add_library(fpas-native-fixture SHARED tests/bootstrap/foreign/fixture.c)
    add_library(fpas-ffi-layout SHARED tests/bootstrap/foreign/fpas-ffi-layout.c)
    add_library(fpas-ffi-stream SHARED tests/bootstrap/foreign/fpas-ffi-stream.c)
    add_library(fpas-ffi-values SHARED tests/bootstrap/foreign/fpas-ffi-values.c)
    add_library(fpas-ffi-callbacks SHARED tests/bootstrap/foreign/fpas-ffi-callbacks.c)
    add_library(fpas-ffi-aggregates SHARED tests/bootstrap/foreign/fpas-ffi-aggregates.c)
    add_library(fpas-ffi-variadic SHARED tests/bootstrap/foreign/fpas-ffi-variadic.c)
    add_library(fpas-ffi-plugin SHARED tests/bootstrap/foreign/fpas-ffi-plugin.c)
    add_library(fpas-ffi-features SHARED tests/bootstrap/foreign/fpas-ffi-features.c)
    add_custom_target(fpas-test-tools DEPENDS stage1 "${FPAS_RUNTIME_ARCHIVE}" fpas-snapshot-test
        fpas-native-fixture fpas-ffi-layout fpas-ffi-stream fpas-ffi-values fpas-ffi-callbacks
        fpas-ffi-aggregates fpas-ffi-variadic fpas-ffi-plugin fpas-ffi-features)
    if(NOT WIN32)
        find_package(Threads REQUIRED)
        target_link_libraries(fpas-native-fixture PRIVATE Threads::Threads)
        target_link_libraries(fpas-ffi-callbacks PRIVATE Threads::Threads)
    endif()
    foreach(fixture IN ITEMS fpas-native-fixture fpas-ffi-layout fpas-ffi-stream
            fpas-ffi-values fpas-ffi-callbacks fpas-ffi-aggregates fpas-ffi-variadic
            fpas-ffi-plugin fpas-ffi-features)
        set_target_properties(${fixture} PROPERTIES
            OUTPUT_NAME "${fixture}"
            RUNTIME_OUTPUT_DIRECTORY "${FPAS_BOOTSTRAP_DIR}"
            LIBRARY_OUTPUT_DIRECTORY "${FPAS_BOOTSTRAP_DIR}"
            ARCHIVE_OUTPUT_DIRECTORY "${FPAS_BOOTSTRAP_DIR}")
    endforeach()
    add_test(NAME bootstrap.version COMMAND stage1 --version)
    add_test(NAME bootstrap.compile-and-start COMMAND "${CMAKE_COMMAND}"
        "-DBOOTSTRAP=$<TARGET_FILE:stage1>"
        "-DSTANDARD=${FPAS_STD_SOURCE}"
        "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/bootstrap/smoke.fpas"
        "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/bootstrap-smoke${CMAKE_EXECUTABLE_SUFFIX}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/bootstrap/smoke.cmake")
endif()
