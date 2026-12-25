# [Documentation](../docs/pascal/program-structure/compiler/native-compiler.md#native-bootstrap)

# Package the MSVC x64 support objects used by generated native code.
get_filename_component(msvc_bin "${CMAKE_AR}" DIRECTORY)
get_filename_component(crt_library "${msvc_bin}/../../../lib/x64/libcmt.lib" ABSOLUTE)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${crt_library}")
execute_process(COMMAND "${CMAKE_AR}" /NOLOGO /LIST "${crt_library}"
    OUTPUT_VARIABLE crt_members OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
string(REPLACE "\r\n" "\n" crt_members "${crt_members}")
string(REPLACE "\n" ";" crt_members "${crt_members}")

foreach(name IN ITEMS fltused gs_cookie gs_report gs_support gshandler amdsecgs cpu_disp processor_features)
    set(member "")
    foreach(path IN LISTS crt_members)
        if(path MATCHES "[/\\\\]${name}[.]obj$")
            set(member "${path}")
            break()
        endif()
    endforeach()
    if(member STREQUAL "")
        message(FATAL_ERROR "The MSVC x64 library lacks ${name}.obj.")
    endif()
    set(object "${CMAKE_CURRENT_BINARY_DIR}/fpas_crt_${name}.obj")
    add_custom_command(OUTPUT "${object}"
        COMMAND "${CMAKE_AR}" /NOLOGO "/EXTRACT:${member}" "/OUT:${object}" "${crt_library}"
        DEPENDS "${crt_library}" "${CMAKE_CURRENT_LIST_FILE}" VERBATIM)
    list(APPEND runtime_crt_objects "${object}")
endforeach()
