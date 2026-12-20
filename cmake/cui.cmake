# [Documentation](../docs/pascal/program-structure/build-source.md#third-party-builds)

# Build the vendored CUI amalgamation as a shared library with its native backend.
set(cui_source "${CMAKE_CURRENT_SOURCE_DIR}/third-party/cui")
add_library(cui SHARED "src/bootstrap/gui/inspection.c")
target_include_directories(cui PUBLIC "${cui_source}/upstream")
target_compile_definitions(cui PUBLIC CUI_SHARED PRIVATE CUI_BUILDING CUI_TEXT_SHAPING)
set_target_properties(cui PROPERTIES C_VISIBILITY_PRESET hidden)

if(WIN32)
    target_compile_definitions(cui PRIVATE WIN32_LEAN_AND_MEAN STBIW_WINDOWS_UTF8)
    if(MSVC)
        target_compile_definitions(cui PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_options(cui PRIVATE /utf-8 /W4 /wd4100 /wd4201 /wd4204 /wd4221
            /wd4244 /wd4267 /wd4305 /wd4456 /wd4459 /wd4996)
    endif()
    target_link_libraries(cui PRIVATE user32 gdi32 opengl32 shell32 imm32 dwmapi comdlg32 ole32)
else()
    find_package(X11 REQUIRED)
    target_compile_options(cui PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
    target_link_libraries(cui PRIVATE X11::X11 Threads::Threads ${CMAKE_DL_LIBS} m)
endif()

set(FPAS_CUI_LICENSES
    "${cui_source}/LICENSE-CUI.txt"
    "${cui_source}/LICENSE-Geist.txt"
    "${cui_source}/LICENSE-Inter.txt"
    "${cui_source}/LICENSE-Lucide.txt"
    "${cui_source}/LICENSE-stb.txt"
    "${cui_source}/LICENSE-Unicode.txt")
