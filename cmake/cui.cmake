# [Documentation](../docs/pascal/program-structure/build/cui-build.md)

# Each SDK ships one CUI window backend. Each window selects a renderer.
set(FPAS_CUI_BACKEND native CACHE STRING "CUI window backend")
set_property(CACHE FPAS_CUI_BACKEND PROPERTY STRINGS native win32 x11 wayland sdl2 sdl3 glfw)
option(FPAS_CUI_GPU "Include Direct3D 12 on Win32 or Vulkan on X11 and Wayland" OFF)
set(cui_backend "${FPAS_CUI_BACKEND}")
if(cui_backend STREQUAL "native")
    if(WIN32)
        set(cui_backend win32)
    else()
        set(cui_backend x11)
    endif()
endif()
if(cui_backend MATCHES "^(sdl2|sdl3|glfw)$")
    if(FPAS_CUI_GPU)
        message(FATAL_ERROR "FPAS_CUI_GPU requires win32, x11 or wayland. ${cui_backend} supports OpenGL and software.")
    endif()
elseif((WIN32 AND NOT cui_backend STREQUAL "win32") OR
       (NOT WIN32 AND NOT cui_backend MATCHES "^(x11|wayland)$"))
    message(FATAL_ERROR "Unsupported FPAS_CUI_BACKEND '${cui_backend}' on ${CMAKE_SYSTEM_NAME}.")
endif()
message(STATUS "CUI window backend: ${cui_backend}, platform GPU renderer: ${FPAS_CUI_GPU}")

set(cui_source "${CMAKE_CURRENT_SOURCE_DIR}/third-party/cui")
set(cui_upstream "${cui_source}/upstream")
add_library(cui SHARED "src/bootstrap/gui/library.c")
target_include_directories(cui PUBLIC "${cui_upstream}")
target_compile_definitions(cui PUBLIC CUI_SHARED PRIVATE CUI_BUILDING CUI_TEXT_SHAPING)
set_target_properties(cui PROPERTIES C_VISIBILITY_PRESET hidden)
if(FPAS_DIST AND NOT WIN32)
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
    target_link_libraries(cui PRIVATE user32 gdi32 opengl32 shell32 imm32 dwmapi comdlg32 ole32)
else()
    target_compile_options(cui PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
    target_link_libraries(cui PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m)
endif()

# Separate upstream sources include the three public headers by their original names.
if(FPAS_CUI_GPU OR cui_backend STREQUAL "wayland")
    set(cui_include "${CMAKE_CURRENT_BINARY_DIR}/cui-include")
    foreach(header cui cui_app cui_render)
        configure_file("${cui_upstream}/cui.h" "${cui_include}/cui/${header}.h" COPYONLY)
    endforeach()
    target_include_directories(cui PRIVATE "${cui_include}")
endif()

if(cui_backend STREQUAL "x11")
    find_package(X11 REQUIRED)
    target_link_libraries(cui PRIVATE X11::X11)
elseif(cui_backend STREQUAL "wayland")
    include("${CMAKE_CURRENT_LIST_DIR}/cui/wayland.cmake")
elseif(cui_backend MATCHES "^(sdl2|sdl3|glfw)$")
    include("${CMAKE_CURRENT_LIST_DIR}/cui/portable.cmake")
endif()

if(FPAS_CUI_GPU)
    if(WIN32)
        target_sources(cui PRIVATE "${cui_upstream}/src/render/cui_render_d3d12.c")
        target_compile_definitions(cui PRIVATE CUI_D3D12)
        target_link_libraries(cui PRIVATE d3d12 dxgi d3dcompiler dxguid)
    else()
        find_package(Vulkan REQUIRED)
        target_sources(cui PRIVATE "${cui_upstream}/src/render/cui_render_vulkan.c")
        target_compile_definitions(cui PRIVATE CUI_VULKAN)
        target_link_libraries(cui PRIVATE Vulkan::Vulkan)
    endif()
endif()

set(FPAS_CUI_LICENSES
    "${cui_source}/LICENSE-CUI.txt"
    "${cui_source}/LICENSE-Geist.txt"
    "${cui_source}/LICENSE-Inter.txt"
    "${cui_source}/LICENSE-Lucide.txt"
    "${cui_source}/LICENSE-stb.txt"
    "${cui_source}/LICENSE-Unicode.txt"
    ${cui_backend_licenses})
