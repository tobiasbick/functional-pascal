# [Documentation](../docs/pascal/program-structure/build/distribution.md)

cmake_minimum_required(VERSION 3.20)
include(ProcessorCount)

get_filename_component(repository "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(CMAKE_HOST_WIN32)
    set(platform win-x64)
    set(suffix ".exe")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    set(platform linux-x64)
    set(suffix "")
else()
    message(FATAL_ERROR "FPAS distributions require x86-64 Windows or Linux.")
endif()

set(build "${repository}/.bootstrap/dist/${platform}")
file(MAKE_DIRECTORY "${build}")
file(LOCK "${build}/dist.lock" GUARD PROCESS TIMEOUT 180)

execute_process(COMMAND "${CMAKE_COMMAND}" -S "${repository}" -B "${build}"
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DFPAS_DIST=ON COMMAND_ERROR_IS_FATAL ANY)

set(parallel)
if(NOT DEFINED ENV{CMAKE_BUILD_PARALLEL_LEVEL})
    ProcessorCount(jobs)
    if(jobs GREATER 0)
        set(parallel --parallel "${jobs}")
    endif()
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${build}" --config Release --target fpas ${parallel}
    COMMAND_ERROR_IS_FATAL ANY)

message(STATUS "Published ${platform} SDK to ${repository}/bin (fpas${suffix}).")
