# [Documentation](../docs/pascal/program-structure/build/cui-build.md)

set(cui_source "${CMAKE_CURRENT_SOURCE_DIR}/third-party/cui")
set(cui_upstream "${cui_source}/upstream")
set(cui_core_dir "${CMAKE_CURRENT_BINARY_DIR}/cui-core")
set(cui_core_c "${cui_core_dir}/cui_core.c")
set(cui_core_script "${CMAKE_CURRENT_LIST_DIR}/cui-core.cmake")

add_custom_command(
    OUTPUT "${cui_core_c}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${cui_upstream}/cui.c" "-DOUTPUT=${cui_core_c}" -P "${cui_core_script}"
    DEPENDS "${cui_upstream}/cui.c" "${cui_core_script}"
    COMMENT "Generating core-only CUI source"
    VERBATIM)

add_library(cui SHARED "src/bootstrap/gui/library.c" "${cui_core_c}")
set_source_files_properties("${cui_core_c}" PROPERTIES HEADER_FILE_ONLY ON)
target_include_directories(cui PUBLIC "${cui_upstream}" PRIVATE "${cui_core_dir}")
target_compile_definitions(cui PUBLIC CUI_SHARED PRIVATE CUI_BUILDING CUI_NO_APP CUI_TEXT_SHAPING)
set_target_properties(cui PROPERTIES C_VISIBILITY_PRESET hidden)
if(NOT WIN32)
    # Packaged libraries must not refer to dependency paths on the build host.
    set_target_properties(cui PROPERTIES SKIP_BUILD_RPATH ON)
endif()

if(WIN32)
    target_compile_definitions(cui PRIVATE WIN32_LEAN_AND_MEAN STBIW_WINDOWS_UTF8)
    if(MSVC)
        target_compile_definitions(cui PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_options(cui PRIVATE /utf-8 /W4 /wd4100 /wd4201 /wd4204 /wd4221
            /wd4244 /wd4267 /wd4305 /wd4456 /wd4459 /wd4996)
    endif()
else()
    target_compile_options(cui PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
    target_link_libraries(cui PRIVATE Threads::Threads m)
endif()

set(FPAS_CUI_LICENSES
    "${cui_source}/LICENSE-CUI.txt"
    "${cui_source}/LICENSE-Geist.txt"
    "${cui_source}/LICENSE-Inter.txt"
    "${cui_source}/LICENSE-Lucide.txt"
    "${cui_source}/LICENSE-stb.txt"
    "${cui_source}/LICENSE-Unicode.txt")
