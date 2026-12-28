# [Documentation](../../docs/pascal/program-structure/build/distribution.md#verification)

cmake_minimum_required(VERSION 3.20)
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
if(DEFINED FIRST)
    include("${root}/cmake/build/state.cmake")
    set(repository "${root}")
    fpas_run("Parallel release probe" "${CMAKE_COMMAND}" -E "${FIRST}"
        COMMAND "${CMAKE_COMMAND}" -E "${SECOND}")
    return()
endif()

# A successful peer must never hide a failed producer.
foreach(first IN ITEMS true false)
    if(first)
        set(second false)
    else()
        set(second true)
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DFIRST=${first}" "-DSECOND=${second}"
        -P "${CMAKE_CURRENT_LIST_FILE}" RESULT_VARIABLE status OUTPUT_VARIABLE log ERROR_QUIET)
    if(status STREQUAL "0" OR NOT log MATCHES "Parallel release probe")
        message(FATAL_ERROR "Release probe ignored a failed producer: ${first}, ${second}")
    endif()
endforeach()

get_filename_component(name "${COMPILER}" NAME)
get_filename_component(archive_name "${ARCHIVE}" NAME)
set(work "${CMAKE_CURRENT_BINARY_DIR}/distribution-test-${ARTIFACT}")
set(bin "${work}/installed/bin")
configure_file("${COMPILER}" "${work}/${name}" COPYONLY)
file(MAKE_DIRECTORY "${bin}/runtime")
file(WRITE "${bin}/${name}" "installed compiler")
file(WRITE "${bin}/runtime/${archive_name}" "installed archive")

# The smoke program makes a valid executable that differs from the compiler.
# A damaged archive must stop the earlier runtime check.
if(ARTIFACT STREQUAL "runtime")
    set(ARCHIVE "${work}/${archive_name}")
    file(WRITE "${ARCHIVE}" "damaged archive")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -DDISTRIBUTION=ON
    "-DCOMPILER=${work}/${name}" "-DOUTPUT=${bin}/${name}"
    "-DCOMPILER_PROJECT=${CMAKE_CURRENT_LIST_DIR}/smoke.fpas"
    "-DSTANDARD_SOURCES=${root}/src/fpas/std" "-DRUNTIME_SOURCES=${root}/src/fpas/runtime"
    "-DRUNTIME_ARCHIVE=${ARCHIVE}" -P "${root}/cmake/bootstrap.cmake"
    RESULT_VARIABLE status ERROR_VARIABLE diagnostic)
if(status STREQUAL "0" OR NOT diagnostic MATCHES "Self-build mismatch for ${ARTIFACT}")
    message(FATAL_ERROR "Expected a ${ARTIFACT} mismatch. ${diagnostic}")
endif()
file(READ "${bin}/${name}" installed)
file(READ "${bin}/runtime/${archive_name}" runtime)
if(NOT installed STREQUAL "installed compiler" OR NOT runtime STREQUAL "installed archive")
    message(FATAL_ERROR "A failed distribution build replaced installed files.")
endif()
