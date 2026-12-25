# [Documentation](../docs/pascal/program-structure/build/build-source.md#build-configuration)

# Build the bootstrap chain and optionally run its C tests.
cmake_minimum_required(VERSION 3.20)

include(ProcessorCount)

set(help [=[
Usage:
  verify dev
  verify quick
  verify full

dev    Incrementally rebuild bin/fpas in development mode with the existing Release host compiler.
       Falls back to the CMake bootstrap when C bootstrap, runtime, or CUI sources change.
quick  Build FPAS and check fpas.workspace.
full   Also run the C bootstrap tests and all workspace tests with fpas test.

Examples:
  .\verify.cmd dev
  .\verify.cmd quick
  .\verify.cmd full
  sh ./verify dev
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
    usage_error("Expected dev, quick, or full.")
endif()

set(mode "${CMAKE_ARGV${first_arg}}")
math(EXPR remaining "${last_arg} - ${first_arg}")
math(EXPR option_index "${first_arg} + 1")
set(option "${CMAKE_ARGV${option_index}}")
if((mode STREQUAL "--help" AND remaining EQUAL 0) OR
        ((mode STREQUAL "dev" OR mode STREQUAL "quick" OR mode STREQUAL "full") AND option STREQUAL "--help" AND remaining EQUAL 1))
    message("${help}")
    return()
endif()
if(NOT mode STREQUAL "dev" AND NOT mode STREQUAL "quick" AND NOT mode STREQUAL "full")
    usage_error("Expected dev, quick, or full.")
endif()

if(NOT remaining EQUAL 0)
    usage_error("Expected 'verify dev', 'verify quick', or 'verify full'.")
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

# Hash sorted relative paths and contents under root.
function(hash_files out_var root)
    set(files ${ARGN})
    list(REMOVE_DUPLICATES files)
    list(SORT files)
    set(lines "")
    foreach(rel IN LISTS files)
        set(full "${root}/${rel}")
        if(EXISTS "${full}" AND NOT IS_DIRECTORY "${full}")
            file(SHA256 "${full}" digest)
            string(APPEND lines "${rel}=${digest}\n")
        else()
            string(APPEND lines "${rel}=MISSING\n")
        endif()
    endforeach()
    string(SHA256 combined "${lines}")
    set(${out_var} "${combined}" PARENT_SCOPE)
endfunction()

function(hash_bootstrap_inputs out_var)
    file(GLOB_RECURSE files RELATIVE "${repository}"
        "${repository}/src/bootstrap/*.c"
        "${repository}/src/bootstrap/*.h"
        "${repository}/src/bootstrap/CMakeLists.txt"
        "${repository}/src/fpas/runtime/*.fpas"
        "${repository}/cmake/native*.cmake"
        "${repository}/cmake/cui*.cmake"
        "${repository}/cmake/runtime-contracts.cmake"
        "${repository}/cmake/embed-binary.cmake"
        "${repository}/cmake/msvc-crt-imports.txt"
        "${repository}/third-party/cui/*.c"
        "${repository}/third-party/cui/*.h"
        "${repository}/third-party/cui/LICENSE*")
    list(APPEND files "LICENSE.md")
    hash_files(digest "${repository}" ${files})
    set(${out_var} "${digest}" PARENT_SCOPE)
endfunction()

function(refresh_dev_host bootstrap_hash)
    set(release_dir "${build}/runtime/Release")
    set(archive_name "${FPAS_TARGET_OS}-${FPAS_TARGET_ARCH}.fpar")
    set(release_compiler "${release_dir}/fpas${FPAS_TARGET_SUFFIX}")
    set(release_archive "${release_dir}/${archive_name}")
    if(EXISTS "${release_compiler}" AND EXISTS "${release_archive}")
        file(MAKE_DIRECTORY "${build}/dev-host/runtime")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${release_compiler}" "${build}/dev-host/fpas${FPAS_TARGET_SUFFIX}"
            COMMAND_ERROR_IS_FATAL ANY)
        execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${release_archive}" "${build}/dev-host/runtime/${archive_name}"
            COMMAND_ERROR_IS_FATAL ANY)
        file(WRITE "${build}/bootstrap-inputs.stamp.new" "${bootstrap_hash}\n")
        file(RENAME "${build}/bootstrap-inputs.stamp.new" "${build}/bootstrap-inputs.stamp")
    endif()
endfunction()

function(sync_std_for_dev host_compiler)
    set(source "${repository}/src/fpas/std")
    set(destination "${repository}/bin/std")
    set(manifest "${repository}/.bootstrap/installed-std.txt")
    file(GLOB_RECURSE units RELATIVE "${source}"
        "${source}/*.fpas" "${source}/*.fpasproj" "${source}/*.workspace")
    list(FILTER units EXCLUDE REGEX "(^|/)[.]")
    set(previous)
    if(EXISTS "${manifest}")
        file(STRINGS "${manifest}" previous)
    endif()
    foreach(unit IN LISTS units)
        configure_file("${source}/${unit}" "${destination}/${unit}" COPYONLY)
    endforeach()
    foreach(unit IN LISTS previous)
        if(NOT unit IN_LIST units)
            set(stale "${destination}/${unit}")
            if(EXISTS "${stale}" AND NOT IS_DIRECTORY "${stale}")
                file(REMOVE "${stale}")
            endif()
        endif()
    endforeach()
    string(REPLACE ";" "\n" installed "${units}")
    file(WRITE "${manifest}.new" "${installed}\n")
    file(RENAME "${manifest}.new" "${manifest}")

    hash_files(std_hash "${destination}" ${units})
    set(index_stamp "${repository}/.bootstrap/std-index.stamp")
    set(index_current OFF)
    if(EXISTS "${destination}/std.index" AND EXISTS "${index_stamp}")
        file(READ "${index_stamp}" saved)
        string(STRIP "${saved}" saved)
        if(saved STREQUAL std_hash)
            set(index_current ON)
        endif()
    endif()
    if(NOT index_current)
        verify_step("Update standard library index" "${host_compiler}"
            --std-root "${destination}" --progress off
            runtime index "${destination}/std.index")
        file(WRITE "${index_stamp}.new" "${std_hash}\n")
        file(RENAME "${index_stamp}.new" "${index_stamp}")
    endif()
endfunction()

function(try_dev_build bootstrap_hash used_out)
    set(${used_out} OFF PARENT_SCOPE)
    set(archive_name "${FPAS_TARGET_OS}-${FPAS_TARGET_ARCH}.fpar")
    if(FPAS_TARGET_OS STREQUAL "windows")
        set(cui_name "cui.dll")
    else()
        set(cui_name "libcui.so")
    endif()
    set(stamp_path "${build}/bootstrap-inputs.stamp")
    if(NOT EXISTS "${stamp_path}")
        return()
    endif()
    file(READ "${stamp_path}" saved_hash)
    string(STRIP "${saved_hash}" saved_hash)
    if(NOT saved_hash STREQUAL bootstrap_hash)
        message(STATUS "[${platform}] Bootstrap, runtime, or CUI inputs changed; running full bootstrap")
        return()
    endif()
    set(release_compiler "${build}/runtime/Release/fpas${FPAS_TARGET_SUFFIX}")
    set(release_archive "${build}/runtime/Release/${archive_name}")
    if(NOT EXISTS "${release_compiler}" OR NOT EXISTS "${release_archive}"
            OR NOT EXISTS "${repository}/bin/runtime/${archive_name}"
            OR NOT EXISTS "${repository}/bin/${cui_name}"
            OR NOT EXISTS "${repository}/bin/std/std.workspace")
        return()
    endif()

    refresh_dev_host("${bootstrap_hash}")
    set(host_compiler "${build}/dev-host/fpas${FPAS_TARGET_SUFFIX}")
    set(dev_output "${build}/dev/fpas${FPAS_TARGET_SUFFIX}")
    file(MAKE_DIRECTORY "${build}/dev" "${repository}/.bootstrap")
    file(LOCK "${repository}/.bootstrap/publish.lock" GUARD FUNCTION TIMEOUT 180)
    unset(ENV{FPAS_RUNTIME_ROOT})
    sync_std_for_dev("${host_compiler}")
    verify_step("Build FPAS (self-hosted dev)" "${host_compiler}"
        --std-root "${repository}/bin/std"
        build --cache-dir "${build}/dev-cache"
        src/fpas/compiler/fpas.fpasproj "${dev_output}")
    set(published "${repository}/bin/fpas${FPAS_TARGET_SUFFIX}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${dev_output}" "${published}"
        COMMAND_ERROR_IS_FATAL ANY)
    file(SHA256 "${published}" compiler_hash)
    message(STATUS "[${platform}] Compiler ${published} (dev, SHA-256 ${compiler_hash})")
    set(${used_out} ON PARENT_SCOPE)
endfunction()

# Configure, build, and run the selected checks for the current host.
function(verify_local)
    file(MAKE_DIRECTORY "${build}")
    file(LOCK "${build}/verify.lock" GUARD FUNCTION TIMEOUT 180 RESULT_VARIABLE lock)
    if(NOT lock STREQUAL "0")
        message(FATAL_ERROR "[${platform}] Could not lock the verification build (${lock}).")
    endif()

    hash_bootstrap_inputs(bootstrap_hash)
    if(mode STREQUAL "dev")
        try_dev_build("${bootstrap_hash}" used_dev)
        if(used_dev)
            message(STATUS "[${platform}] Self-hosted dev build complete")
            return()
        endif()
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
    refresh_dev_host("${bootstrap_hash}")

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
