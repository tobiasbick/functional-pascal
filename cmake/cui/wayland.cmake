# [Documentation](../../docs/pascal/program-structure/build/cui-build.md#wayland)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CUI_WL REQUIRED IMPORTED_TARGET wayland-client wayland-egl wayland-cursor xkbcommon)
pkg_check_modules(CUI_PROTOCOLS REQUIRED wayland-protocols>=1.31)
pkg_get_variable(cui_protocols_dir wayland-protocols pkgdatadir)
find_program(CUI_WAYLAND_SCANNER wayland-scanner REQUIRED)

set(cui_wayland_dir "${CMAKE_CURRENT_BINARY_DIR}/cui-wayland")
file(MAKE_DIRECTORY "${cui_wayland_dir}")
foreach(protocol IN ITEMS
        stable/xdg-shell/xdg-shell
        stable/viewporter/viewporter
        staging/fractional-scale/fractional-scale-v1
        unstable/xdg-decoration/xdg-decoration-unstable-v1)
    get_filename_component(name "${protocol}" NAME)
    set(xml "${cui_protocols_dir}/${protocol}.xml")
    set(header "${cui_wayland_dir}/${name}-client-protocol.h")
    set(code "${cui_wayland_dir}/${name}-protocol.c")
    add_custom_command(OUTPUT "${header}" "${code}"
        COMMAND "${CUI_WAYLAND_SCANNER}" client-header "${xml}" "${header}"
        COMMAND "${CUI_WAYLAND_SCANNER}" private-code "${xml}" "${code}"
        DEPENDS "${xml}" VERBATIM)
    target_sources(cui PRIVATE "${header}" "${code}")
endforeach()

# Omit the built-in X11 app layer. library.c includes the shared app loop once.
target_compile_definitions(cui PRIVATE CUI_NO_APP CUI_WAYLAND)
target_include_directories(cui PRIVATE "${cui_wayland_dir}" "${cui_upstream}/src/platform")
target_sources(cui PRIVATE
    "${cui_upstream}/src/platform/cui_app_wayland.c"
    "${cui_upstream}/src/platform/cui_dialogs.c")
target_link_libraries(cui PRIVATE PkgConfig::CUI_WL)
