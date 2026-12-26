# [Documentation](../docs/pascal/program-structure/compiler/native-compiler.md)

set(runtime_source "${CMAKE_CURRENT_BINARY_DIR}/fpas_bootstrap_runtime.c")
set(runtime_imports "${CMAKE_CURRENT_BINARY_DIR}/fpas_runtime_imports.map")
add_custom_command(OUTPUT "${runtime_source}" "${runtime_imports}"
    COMMAND "$<TARGET_FILE:fpas-runtime-source>" "${FPAS_RUNTIME_SOURCE}" "${runtime_source}.new" "${runtime_imports}.new"
    COMMAND "${CMAKE_COMMAND}" -E rename "${runtime_source}.new" "${runtime_source}"
    COMMAND "${CMAKE_COMMAND}" -E rename "${runtime_imports}.new" "${runtime_imports}"
    DEPENDS fpas-runtime-source ${FPAS_RUNTIME_SOURCES}
    COMMENT "Generating the C bootstrap's runtime from FPAS source"
    VERBATIM)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties("${runtime_source}" PROPERTIES COMPILE_OPTIONS "-fno-builtin")
endif()

set(FPAS_NATIVE_CORE_SOURCES
    src/bootstrap/codegen/compile.c src/bootstrap/codegen/buffer.c src/bootstrap/codegen/publication.c
    src/bootstrap/codegen/platform_symbols.c src/bootstrap/codegen/reachability.c src/bootstrap/codegen/placement.c)
if(FPAS_TARGET_ARCH STREQUAL "x86_64")
    set(FPAS_NATIVE_ARCH_SOURCES
        src/bootstrap/codegen/x64/encode.c src/bootstrap/codegen/x64/generate.c src/bootstrap/codegen/x64/globals.c src/bootstrap/codegen/x64/integer.c src/bootstrap/codegen/x64/memory.c
        src/bootstrap/codegen/x64/runtime.c src/bootstrap/codegen/x64/array_updates.c src/bootstrap/codegen/x64/object_reads.c
        src/bootstrap/codegen/x64/floats.c src/bootstrap/codegen/x64/places.c src/bootstrap/codegen/x64/foreign.c src/bootstrap/codegen/x64/raw_call.c
        src/bootstrap/codegen/x64/system.c src/bootstrap/codegen/x64/comparison.c src/bootstrap/codegen/x64/tasks.c src/bootstrap/codegen/x64/assertions.c
        src/bootstrap/codegen/x64/bootstrap_fixups.c)
    if(FPAS_TARGET_FORMAT STREQUAL "elf")
        list(APPEND FPAS_NATIVE_ARCH_SOURCES src/bootstrap/codegen/x64/elf_relocations.c)
    endif()
else()
    message(FATAL_ERROR "Unsupported native codegen processor: ${FPAS_TARGET_ARCH}")
endif()
set(FPAS_NATIVE_CODEGEN_SOURCES ${FPAS_NATIVE_CORE_SOURCES} ${FPAS_NATIVE_ARCH_SOURCES})

if(FPAS_TARGET_FORMAT STREQUAL "pe")
    set(writer_sources src/bootstrap/codegen/pe/writer.c src/bootstrap/codegen/pe/imports.c src/bootstrap/codegen/pe/bootstrap_header.c
        src/bootstrap/codegen/pe/coff.c src/bootstrap/codegen/pe/coff_link.c
        src/bootstrap/codegen/pe/coff_imports.c)
elseif(FPAS_TARGET_FORMAT STREQUAL "elf")
    set(writer_sources src/bootstrap/codegen/elf/writer.c src/bootstrap/codegen/elf/runtime_object.c src/bootstrap/codegen/elf/bootstrap_header.c
        src/bootstrap/codegen/elf/object_input.c)
else()
    message(FATAL_ERROR "Unsupported native object format: ${FPAS_TARGET_FORMAT}")
endif()
add_library(fpas_bootstrap_runtime OBJECT "${runtime_source}")
target_include_directories(fpas_bootstrap_runtime PRIVATE src/bootstrap src/bootstrap/ir src/bootstrap/support)
target_link_libraries(fpas_bootstrap_runtime PRIVATE fpas_bootstrap_target)
add_library(fpas_runtime_abi OBJECT src/bootstrap/runtime/context_bridge.c src/bootstrap/support/host/native.c)
target_include_directories(fpas_runtime_abi PRIVATE src/bootstrap src/bootstrap/ir src/bootstrap/support)
target_link_libraries(fpas_runtime_abi PRIVATE fpas_bootstrap_target)
add_dependencies(fpas_bootstrap_runtime fpas_runtime_abi)

if(FPAS_TARGET_CRT STREQUAL "ucrt")
    include(cmake/native-msvc.cmake)
    add_executable(fpas-coff-archive src/bootstrap/output/coff_archive.c src/bootstrap/codegen/pe/coff.c)
    target_include_directories(fpas-coff-archive PRIVATE src/bootstrap)
    target_link_libraries(fpas-coff-archive PRIVATE fpas_compiler_files fpas_bootstrap_target)
    set(runtime_objects "${CMAKE_CURRENT_BINARY_DIR}/fpas_bootstrap_runtime.lib")
    add_custom_command(OUTPUT "${runtime_objects}"
        COMMAND "${CMAKE_AR}" /NOLOGO "/OUT:${runtime_objects}.full.lib" $<TARGET_OBJECTS:fpas_bootstrap_runtime> ${runtime_crt_objects}
        COMMAND "$<TARGET_FILE:fpas-coff-archive>" "${runtime_objects}.full.lib" "${runtime_objects}.new"
        COMMAND "${CMAKE_COMMAND}" -E rename "${runtime_objects}.new" "${runtime_objects}"
        DEPENDS fpas-coff-archive fpas_bootstrap_runtime $<TARGET_OBJECTS:fpas_bootstrap_runtime> ${runtime_crt_objects}
        BYPRODUCTS "${runtime_objects}.full.lib"
        COMMAND_EXPAND_LISTS VERBATIM)
    set(bundle_imports "${runtime_imports}")
    set(bundle_extra_imports "${CMAKE_CURRENT_SOURCE_DIR}/cmake/msvc-crt-imports.txt")
else()
    set_target_properties(fpas_bootstrap_runtime PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
    target_compile_options(fpas_bootstrap_runtime PRIVATE -ffunction-sections -fdata-sections -fno-stack-protector
        -fno-asynchronous-unwind-tables -fno-unwind-tables)
    set(runtime_objects $<TARGET_OBJECTS:fpas_bootstrap_runtime>)
    set(bundle_imports "")
    set(bundle_extra_imports "")
endif()

set(bundled_objects "${CMAKE_CURRENT_BINARY_DIR}/fpas_bootstrap_objects.c")
add_custom_command(OUTPUT "${bundled_objects}"
    COMMAND "${CMAKE_COMMAND}" "-DRUNTIME=${runtime_objects}" "-DIMPORTS=${bundle_imports}"
        "-DEXTRA_IMPORTS=${bundle_extra_imports}" "-DOUTPUT=${bundled_objects}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed-binary.cmake"
    DEPENDS fpas_bootstrap_runtime "${runtime_objects}" ${bundle_imports} ${bundle_extra_imports}
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed-binary.cmake"
    VERBATIM)
add_library(fpas_bootstrap_codegen STATIC ${FPAS_NATIVE_CODEGEN_SOURCES} ${writer_sources}
    src/bootstrap/codegen/bootstrap_runtime.c
    src/bootstrap/codegen/bootstrap_reachability.c
    src/bootstrap/codegen/bootstrap_placement.c "${bundled_objects}")
target_include_directories(fpas_bootstrap_codegen PUBLIC src/bootstrap)
target_link_libraries(fpas_bootstrap_codegen PUBLIC fpas_compiler_ir PRIVATE fpas_bootstrap_target)
if(FPAS_TARGET_FORMAT STREQUAL "pe")
    target_link_libraries(fpas_bootstrap_codegen PUBLIC fpas_compiler_files)
    target_sources(fpas_bootstrap_codegen PRIVATE src/bootstrap/codegen/pe/bootstrap_imports.c
        src/bootstrap/codegen/pe/bootstrap_relocations.c)
elseif(FPAS_TARGET_CRT STREQUAL "glibc")
    target_sources(fpas_bootstrap_codegen PRIVATE src/bootstrap/codegen/elf/glibc_loader.c)
else()
    message(FATAL_ERROR "Unsupported native loader for ${FPAS_TARGET_CRT}")
endif()
target_link_libraries(fpas-bootstrap PRIVATE fpas_bootstrap_codegen)

# The Visual Studio driver serializes projects. Compile independent C files together.
if(MSVC AND CMAKE_GENERATOR MATCHES "Visual Studio" AND NOT DEFINED ENV{CMAKE_BUILD_PARALLEL_LEVEL})
    foreach(target IN ITEMS fpas_compiler_ir fpas_bootstrap_frontend fpas_bootstrap_codegen)
        target_compile_options(${target} PRIVATE /MP)
    endforeach()
endif()
