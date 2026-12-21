# [Documentation](../docs/pascal/program-structure/build-source.md#build-configuration)

# Build the bootstrap chain and optionally run its C tests.
cmake_minimum_required(VERSION 3.20)

include(ProcessorCount)

set(help [=[
Usage:
  verify quick
  verify full

quick  Build FPAS and check fpas.workspace.
full   Also run the C bootstrap tests and all workspace tests with fpas test.

Examples:
  .\verify.cmd quick
  .\verify.cmd full
  sh ./verify quick
  sh ./verify full
]=])

# Report the reason for an invalid verification command and exit.
function(usage_error reason)
    message(FATAL_ERROR "${reason} Run verify --help for examples.")
endfunction()

math(EXPR last_arg "${CMAKE_ARGC} - 1")
foreach(index RANGE 0 ${last_arg})
    if(CMAKE_ARGV${index} STREQUAL "--")
        math(EXPR first_arg "${index} + 1")
        break()
    endif()
endforeach()
if(NOT DEFINED first_arg OR first_arg GREATER last_arg)
    usage_error("Expected quick or full.")
endif()

set(mode "${CMAKE_ARGV${first_arg}}")
math(EXPR remaining "${last_arg} - ${first_arg}")
math(EXPR option_index "${first_arg} + 1")
set(option "${CMAKE_ARGV${option_index}}")
if((mode STREQUAL "--help" AND remaining EQUAL 0) OR
        ((mode STREQUAL "quick" OR mode STREQUAL "full") AND option STREQUAL "--help" AND remaining EQUAL 1))
    message("${help}")
    return()
endif()
if(NOT mode STREQUAL "quick" AND NOT mode STREQUAL "full")
    usage_error("Expected quick or full.")
endif()

if(NOT remaining EQUAL 0)
    usage_error("Expected 'verify quick' or 'verify full'.")
endif()

get_filename_component(repository "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
include("${CMAKE_CURRENT_LIST_DIR}/native-target.cmake")
cmake_host_system_information(RESULT host_processor QUERY OS_PLATFORM)
fpas_select_native_target("${CMAKE_HOST_SYSTEM_NAME}" "${host_processor}")
set(platform "${CMAKE_HOST_SYSTEM_NAME}")
if(FPAS_TARGET_OS STREQUAL "linux" AND DEFINED ENV{WSL_DISTRO_NAME})
    set(platform "WSL")
endif()
string(TOLOWER "${platform}" platform_key)
set(build "${repository}/.bootstrap/verify/${platform_key}")

# Run executable with the supplied arguments and identify failures by phase.
function(verify_step phase executable)
    message(STATUS "[${platform}] ${phase}")
    execute_process(COMMAND "${executable}" ${ARGN}
        WORKING_DIRECTORY "${repository}"
        RESULT_VARIABLE result)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "[${platform}] ${phase} failed (${result}).")
    endif()
endfunction()

# Configure, build, and run the selected checks for the current host.
function(verify_local)
    file(MAKE_DIRECTORY "${build}")
    file(LOCK "${build}/verify.lock" GUARD FUNCTION TIMEOUT 180 RESULT_VARIABLE lock)
    if(NOT lock STREQUAL "0")
        message(FATAL_ERROR "[${platform}] Could not lock the verification build (${lock}).")
    endif()

    if(NOT EXISTS "${build}/configured" OR NOT EXISTS "${build}/CMakeCache.txt")
        verify_step("Configure" "${CMAKE_COMMAND}" -S "${repository}" -B "${build}"
            -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON)
        file(TOUCH "${build}/configured")
    endif()
    set(parallel)
    if(NOT DEFINED ENV{CMAKE_BUILD_PARALLEL_LEVEL})
        file(STRINGS "${build}/CMakeCache.txt" visual_studio REGEX "^CMAKE_GENERATOR:INTERNAL=Visual Studio")
        if(visual_studio)
            set(parallel --parallel 1)
        else()
            ProcessorCount(jobs)
            if(jobs GREATER 0)
                set(parallel --parallel "${jobs}")
            endif()
        endif()
    endif()
    verify_step("Bootstrap FPAS" "${CMAKE_COMMAND}" --build "${build}" --config Release --target fpas ${parallel})

    set(compiler "${repository}/bin/fpas${FPAS_TARGET_SUFFIX}")
    file(SHA256 "${compiler}" compiler_hash)
    message(STATUS "[${platform}] Compiler ${compiler} (SHA-256 ${compiler_hash})")
    if(mode STREQUAL "full")
        verify_step("Build C bootstrap tests" "${CMAKE_COMMAND}" --build "${build}" --config Release
            --target fpas-verifier-metadata-test fpas-bignum-divide-test
                fpas-runtime-reachability-test
                fpas-native-fixture fpas-ffi-layout fpas-ffi-stream
                fpas-ffi-values fpas-ffi-callbacks fpas-ffi-aggregates fpas-ffi-variadic
                fpas-ffi-plugin fpas-ffi-features
            ${parallel})
        get_filename_component(cmake_bin "${CMAKE_COMMAND}" DIRECTORY)
        set(ctest_parallel)
        if(NOT DEFINED ENV{CTEST_PARALLEL_LEVEL})
            ProcessorCount(ctest_jobs)
            if(ctest_jobs GREATER 1)
                set(ctest_parallel --parallel "${ctest_jobs}")
            endif()
        endif()
        verify_step("Bootstrap C tests" "${cmake_bin}/ctest" --test-dir "${build}" -C Release --output-on-failure --no-tests=error ${ctest_parallel})
    endif()
    message(STATUS "[${platform}] Bootstrap complete")
endfunction()

verify_local()
