# [Documentation](../docs/pascal/program-structure/build/snapshot.md)

# The snapshot already contains the full CLI, compiler and its own runtime.
set(snapshot "${CMAKE_CURRENT_SOURCE_DIR}/src/snapshot")
set(seed "${snapshot}/${FPAS_TARGET_OS}")
file(GLOB parts CONFIGURE_DEPENDS "${seed}/part*.c")
add_executable(stage1 "${seed}/bootstrap.c" ${parts})
target_compile_definitions(stage1 PRIVATE FPAS_SPLIT)
set_target_properties(stage1 PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${FPAS_BOOTSTRAP_DIR}")
target_include_directories(stage1 PRIVATE "${snapshot}/support")
if(MSVC)
    target_compile_options(stage1 PRIVATE /W3 /bigobj)
    if(CMAKE_GENERATOR MATCHES "Visual Studio" AND NOT DEFINED ENV{CMAKE_BUILD_PARALLEL_LEVEL})
        target_compile_options(stage1 PRIVATE /MP8)
    endif()
    target_link_options(stage1 PRIVATE /STACK:67108864)
    target_link_libraries(stage1 PRIVATE ws2_32 ntdll shell32 bcrypt secur32 crypt32 advapi32)
else()
    target_compile_options(stage1 PRIVATE -Wall -fno-builtin "$<$<CONFIG:Release>:-O1>")
    target_link_libraries(stage1 PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m :libssl.so.3 :libcrypto.so.3)
endif()

set(driver "${CMAKE_COMMAND}" -E env --unset=FPAS_RUNTIME_ROOT --unset=FPAS_STD_ROOT
    --unset=FPAS_CACHE_DIR --unset=FPAS_OUTPUT "$<TARGET_FILE:stage1>"
    --std-root "${FPAS_STD_SOURCE}" --progress off)
add_custom_command(OUTPUT "${FPAS_RUNTIME_ARCHIVE}"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${FPAS_RUNTIME_ROOT}" "${FPAS_BOOTSTRAP_DIR}/runtime"
    COMMAND ${driver} runtime build --force
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS stage1 ${FPAS_RUNTIME_SOURCES} ${FPAS_RUNTIME_STD}
    COMMENT "Compiling the target runtime archive with Stage 1"
    VERBATIM)
add_custom_command(OUTPUT "${FPAS_COMPILER_EXECUTABLE}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${FPAS_COMPILER_EXECUTABLE}.new"
    COMMAND ${driver} build --release --cache-max-mb 0 --cache-dir "${FPAS_BOOTSTRAP_DIR}/cache"
        "${FPAS_COMPILER_PROJECT}" "${FPAS_COMPILER_EXECUTABLE}.new"
    COMMAND "${CMAKE_COMMAND}" -E rename "${FPAS_COMPILER_EXECUTABLE}.new" "${FPAS_COMPILER_EXECUTABLE}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS stage1 "${FPAS_RUNTIME_ARCHIVE}" "${FPAS_COMPILER_SOURCE}"
        ${FPAS_COMPILER_PROJECTS} ${FPAS_COMPILER_SOURCES} ${FPAS_COMPILER_STD}
    COMMENT "Building the self-hosted FPAS compiler and CLI"
    VERBATIM)
