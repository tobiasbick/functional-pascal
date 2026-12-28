# [Documentation](docs/pascal/program-structure/build/build-source.md#build-configuration)

# Build the bootstrap chain and register its C tests.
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

add_library(fpas_bootstrap_target INTERFACE)
foreach(property IN ITEMS OS ARCH ABI FORMAT CRT)
    string(TOUPPER "${FPAS_TARGET_${property}}" value)
    target_compile_definitions(fpas_bootstrap_target INTERFACE "FPN_TARGET_${property}_${value}=1")
endforeach()
string(TOUPPER "${FPAS_TARGET_OS}" target_os)
target_compile_definitions(fpas_bootstrap_target INTERFACE
    "FPN_TARGET_OS_NAME=\"${FPAS_TARGET_OS}\""
    "FPN_TARGET_ARCH_NAME=\"${FPAS_TARGET_ARCH}\""
    "FPN_TARGET_OS_ID=FPAS_OS_${target_os}")

option(BUILD_TESTING "Register the C bootstrap tests" ON)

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

if(WIN32)
    set(FPAS_BOOTSTRAP_FILE_SOURCES src/bootstrap/support/platform/filesystem/file_io_windows.c)
    set(FPAS_PLATFORM_TEXT_SOURCE src/bootstrap/support/platform/text/windows_text.c)
else()
    set(FPAS_BOOTSTRAP_FILE_SOURCES src/bootstrap/support/platform/filesystem/file_io_posix.c)
endif()
if(MSVC)
    add_compile_options(/W4)
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(fpas_compiler_ir STATIC
    src/bootstrap/support/host/catalog.c
    src/bootstrap/support/numeric/arithmetic.c
    src/bootstrap/support/numeric/bignum.c
    src/bootstrap/support/numeric/binary.c
    src/bootstrap/support/numeric/conversion.c
    src/bootstrap/support/numeric/decimal.c
    src/bootstrap/support/numeric/integer.c
    src/bootstrap/support/numeric/integer_bits.c
    src/bootstrap/support/numeric/number.c
    src/bootstrap/support/numeric/rounding.c
    src/bootstrap/ir/program.c
    src/bootstrap/ir/type_names.c
    src/bootstrap/support/text/utf8.c
    src/bootstrap/ir/verify/flow.c
    src/bootstrap/ir/verify/graph/effects.c
    src/bootstrap/ir/verify/graph/graphs.c
    src/bootstrap/ir/verify/instructions/collections.c
    src/bootstrap/ir/verify/instructions/instruction.c
    src/bootstrap/ir/verify/instructions/links.c
    src/bootstrap/ir/verify/instructions/runtime.c
    src/bootstrap/ir/verify/instructions/scalars.c
    src/bootstrap/ir/verify/descriptors.c
    src/bootstrap/ir/verify/layout/types.c
    src/bootstrap/ir/verify/ownership.c
    src/bootstrap/ir/verify/places.c
    src/bootstrap/ir/verify/verify.c
)
target_include_directories(fpas_compiler_ir PUBLIC src/bootstrap/ir src/bootstrap/support)
include(cmake/runtime-contracts.cmake)
fpas_runtime_contracts(fpas_compiler_ir)

add_library(fpas_compiler_files STATIC
    ${FPAS_BOOTSTRAP_FILE_SOURCES} ${FPAS_PLATFORM_TEXT_SOURCE}
    src/bootstrap/support/platform/entry.c
)
target_link_libraries(fpas_compiler_files PUBLIC fpas_compiler_ir)
set(FPAS_BOOTSTRAP_DIR "${CMAKE_CURRENT_BINARY_DIR}/runtime/$<CONFIG>")

add_subdirectory(src/bootstrap)

set(FPAS_COMPILER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/fpas.fpas")
# Keep the checkout path out of the compiler's stack traces.
set(FPAS_COMPILER_PROJECT "src/fpas/compiler/fpas.fpasproj")
set(FPAS_STAGE1_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/bootstrap.fpas")
set(FPAS_STD_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/std")
set(FPAS_THIRD_PARTY_LICENSES ${FPAS_CUI_LICENSES})
file(GLOB_RECURSE FPAS_COMPILER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/compiler/*.fpas"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/compiler/*.fpasm")
set(FPAS_STAGE1_SOURCES ${FPAS_COMPILER_SOURCES})
list(FILTER FPAS_STAGE1_SOURCES EXCLUDE REGEX "[.]fpasm$")
list(FILTER FPAS_STAGE1_SOURCES EXCLUDE REGEX
    "/src/fpas/compiler/compiler/(cli/|analysis/|output/(cache/|buildevents\\.fpas$|commands\\.fpas$|incremental\\.fpas$|runtimearchive\\.fpas$|stdarchive\\.fpas$)|semantic/driver/cache(\\.fpas$|/)|workspace/(cache(\\.fpas$|/)|cachedirectory\\.fpas$|stdunits\\.fpas$))")
file(GLOB FPAS_COMPILER_PROJECTS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/compiler/*.fpasproj")
file(GLOB_RECURSE FPAS_STD_SOURCES CONFIGURE_DEPENDS
    "${FPAS_STD_SOURCE}/*.fpas"
    "${FPAS_STD_SOURCE}/*.fpasm"
    "${FPAS_STD_SOURCE}/*.fpasproj"
    "${FPAS_STD_SOURCE}/*.workspace")
set(FPAS_COMPILER "${CMAKE_CURRENT_SOURCE_DIR}/bin/fpas${CMAKE_EXECUTABLE_SUFFIX}")
set(FPAS_RUNTIME_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/src/fpas/runtime")
set(FPAS_RUNTIME_SOURCE "${FPAS_RUNTIME_ROOT}/runtime.fpas")
file(GLOB_RECURSE FPAS_RUNTIME_SOURCES CONFIGURE_DEPENDS
    "${FPAS_RUNTIME_ROOT}/*.fpas")
include(cmake/native.cmake)
include(cmake/build/imports.cmake)
fpas_standard_dependencies(FPAS_STAGE1_STD "${FPAS_STAGE1_SOURCE}" ${FPAS_STAGE1_SOURCES})
fpas_standard_dependencies(FPAS_RUNTIME_STD ${FPAS_RUNTIME_SOURCES})
fpas_standard_dependencies(FPAS_COMPILER_STD "${FPAS_COMPILER_SOURCE}" ${FPAS_COMPILER_SOURCES})

set(FPAS_STAGE1 "${FPAS_BOOTSTRAP_DIR}/stage1${CMAKE_EXECUTABLE_SUFFIX}")
set(FPAS_COMPILER_EXECUTABLE "${FPAS_BOOTSTRAP_DIR}/fpas${CMAKE_EXECUTABLE_SUFFIX}")
set(FPAS_RUNTIME_ARCHIVE "${FPAS_BOOTSTRAP_DIR}/${FPAS_TARGET_OS}-${FPAS_TARGET_ARCH}.fpar")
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
add_custom_command(OUTPUT "${FPAS_STAGE1}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${FPAS_STAGE1}.new"
    COMMAND "$<TARGET_FILE:fpas-bootstrap>" --std-root "${FPAS_STD_SOURCE}"
        "${FPAS_STAGE1_SOURCE}" "${FPAS_STAGE1}.new"
    COMMAND "${CMAKE_COMMAND}" -E rename "${FPAS_STAGE1}.new" "${FPAS_STAGE1}"
    DEPENDS fpas-bootstrap "${FPAS_STAGE1_SOURCE}" ${FPAS_STAGE1_SOURCES} ${FPAS_STAGE1_STD}
    COMMENT "Building the stage 1 compiler with fpas-bootstrap"
    VERBATIM)
add_custom_command(OUTPUT "${FPAS_RUNTIME_ARCHIVE}"
    COMMAND "${FPAS_STAGE1}" --runtime "${FPAS_RUNTIME_ARCHIVE}.new" "${FPAS_STD_SOURCE}" "${FPAS_RUNTIME_SOURCE}"
    COMMAND "${CMAKE_COMMAND}" -E rename "${FPAS_RUNTIME_ARCHIVE}.new" "${FPAS_RUNTIME_ARCHIVE}"
    DEPENDS "${FPAS_STAGE1}" ${FPAS_RUNTIME_SOURCES} ${FPAS_RUNTIME_STD}
    COMMENT "Compiling the target runtime archive"
    VERBATIM)
add_custom_command(OUTPUT "${FPAS_COMPILER_EXECUTABLE}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${FPAS_COMPILER_EXECUTABLE}.new"
    COMMAND "${FPAS_STAGE1}"
        "${FPAS_COMPILER_PROJECT}" "${FPAS_COMPILER_EXECUTABLE}.new" "${FPAS_STD_SOURCE}" "${FPAS_RUNTIME_ARCHIVE}"
    COMMAND "${CMAKE_COMMAND}" -E rename "${FPAS_COMPILER_EXECUTABLE}.new" "${FPAS_COMPILER_EXECUTABLE}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS "${FPAS_STAGE1}" "${FPAS_RUNTIME_ARCHIVE}" "${FPAS_COMPILER_SOURCE}"
        ${FPAS_COMPILER_PROJECTS} ${FPAS_COMPILER_SOURCES} ${FPAS_COMPILER_STD}
    COMMENT "Building the self-hosted FPAS compiler and CLI"
    VERBATIM)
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
    add_executable(fpas-verifier-metadata-test tests/bootstrap/verifier_metadata.c)
    target_link_libraries(fpas-verifier-metadata-test PRIVATE fpas_compiler_ir)
    add_executable(fpas-bignum-divide-test tests/bootstrap/bignum_divide.c)
    target_link_libraries(fpas-bignum-divide-test PRIVATE fpas_compiler_ir)
    add_executable(fpas-runtime-reachability-test tests/bootstrap/runtime_reachability.c
        src/bootstrap/output/runtime_reachability.c)
    target_include_directories(fpas-runtime-reachability-test PRIVATE src/bootstrap)
    add_executable(fpas-object-relocations-test tests/bootstrap/object_relocations.c)
    target_link_libraries(fpas-object-relocations-test PRIVATE fpas_bootstrap_codegen fpas_bootstrap_target)
    add_library(fpas-native-fixture SHARED tests/bootstrap/foreign/fixture.c)
    add_library(fpas-ffi-layout SHARED tests/bootstrap/foreign/fpas-ffi-layout.c)
    add_library(fpas-ffi-stream SHARED tests/bootstrap/foreign/fpas-ffi-stream.c)
    add_library(fpas-ffi-values SHARED tests/bootstrap/foreign/fpas-ffi-values.c)
    add_library(fpas-ffi-callbacks SHARED tests/bootstrap/foreign/fpas-ffi-callbacks.c)
    add_library(fpas-ffi-aggregates SHARED tests/bootstrap/foreign/fpas-ffi-aggregates.c)
    add_library(fpas-ffi-variadic SHARED tests/bootstrap/foreign/fpas-ffi-variadic.c)
    add_library(fpas-ffi-plugin SHARED tests/bootstrap/foreign/fpas-ffi-plugin.c)
    add_library(fpas-ffi-features SHARED tests/bootstrap/foreign/fpas-ffi-features.c)
    add_custom_target(fpas-test-tools DEPENDS fpas-bootstrap
        fpas-verifier-metadata-test fpas-bignum-divide-test fpas-runtime-reachability-test
        fpas-object-relocations-test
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
    add_test(NAME bootstrap.verifier-metadata COMMAND fpas-verifier-metadata-test)
    add_test(NAME bootstrap.bignum-divide COMMAND fpas-bignum-divide-test)
    add_test(NAME bootstrap.runtime-reachability COMMAND fpas-runtime-reachability-test)
    add_test(NAME bootstrap.object-relocations COMMAND fpas-object-relocations-test)
    add_test(NAME bootstrap.compile-and-start COMMAND "${CMAKE_COMMAND}"
        "-DBOOTSTRAP=$<TARGET_FILE:fpas-bootstrap>"
        "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/bootstrap/smoke.fpas"
        "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/bootstrap-smoke${CMAKE_EXECUTABLE_SUFFIX}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/bootstrap/smoke.cmake")
endif()
