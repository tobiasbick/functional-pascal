# [Documentation](../../docs/pascal/program-structure/build/bootstrap.md)

cmake_minimum_required(VERSION 3.20)
file(REMOVE "${OUTPUT}")
set(driver "${CMAKE_COMMAND}" -E env --unset=FPAS_RUNTIME_ROOT --unset=FPAS_OUTPUT
    "${BOOTSTRAP}" --std-root "${STANDARD}" --progress off build --release --cache-dir "${OUTPUT}.cache")
execute_process(COMMAND ${driver} "${SOURCE}" "${OUTPUT}"
    COMMAND_ERROR_IS_FATAL ANY TIMEOUT 30)
execute_process(COMMAND "${OUTPUT}"
    COMMAND_ERROR_IS_FATAL ANY TIMEOUT 10)

execute_process(
    COMMAND ${driver} "${CMAKE_CURRENT_LIST_DIR}/duplicate_import.fpas" "${OUTPUT}.invalid"
    RESULT_VARIABLE result ERROR_VARIABLE diagnostic TIMEOUT 30)
if(NOT result STREQUAL "1" OR NOT diagnostic MATCHES "duplicate_import[.]fpas:6:6: error FP3001: Duplicate import Std[.]Io[.]Fs")
    message(FATAL_ERROR "Expected a duplicate import diagnostic. Got ${result} ${diagnostic}")
endif()
