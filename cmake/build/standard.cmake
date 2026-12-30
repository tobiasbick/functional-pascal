# [Documentation](../../docs/pascal/program-structure/build/build-source.md#build-driver)

# The first process in a CMake pipeline must not write to the other compiler's stdin.
# Keep diagnostics on stderr even when the second compiler exits first.
if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    cmake_minimum_required(VERSION 3.20)
    execute_process(COMMAND "${sdk}/${exe}" --std-root "${sdk}/std" --progress off
        runtime std-lib "${sdk}/std/std.fplib" OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
    return()
endif()

function(fpas_standard)
    string(SHA256 lib_key "${unit_key}:${std_key}")
    fpas_current(valid std "${lib_key}" "${sdk}" std/std.fplib)
    set(concurrent OFF)
    if(task STREQUAL "dist")
        if(NOT valid AND jobs GREATER 1 AND NOT "$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "1")
            set(concurrent ON)
        else()
            fpas_verify_release()
        endif()
    endif()
    if(valid)
        return()
    endif()
    # Do not let the compiler discover the previous index while walking a new SDK.
    file(REMOVE "${sdk}/std/std.fplib")
    if(concurrent)
        fpas_verify_release("${CMAKE_COMMAND}" "-Dsdk=${sdk}" "-Dexe=${exe}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_FILE}")
    else()
        fpas_run("Build standard library" ${driver} runtime std-lib "${sdk}/std/std.fplib")
    endif()
    fpas_record(std "${lib_key}" "${sdk}" std/std.fplib)
endfunction()
