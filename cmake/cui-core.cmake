# [Documentation](../docs/pascal/program-structure/build/cui-build.md)

if(NOT DEFINED INPUT OR "${INPUT}" STREQUAL "")
    message(FATAL_ERROR "cui-core.cmake requires -DINPUT=<path>")
endif()
if(NOT DEFINED OUTPUT OR "${OUTPUT}" STREQUAL "")
    message(FATAL_ERROR "cui-core.cmake requires -DOUTPUT=<path>")
endif()
if(NOT EXISTS "${INPUT}")
    message(FATAL_ERROR "Missing CUI input file: ${INPUT}")
endif()

file(READ "${INPUT}" source)

set(gl_marker "/* ==== src/render/cui_render_gl.c ==== */")
set(app_marker "#ifndef CUI_NO_APP")

string(FIND "${source}" "${gl_marker}" gl_start)
string(FIND "${source}" "${app_marker}" app_start)

if(gl_start LESS 0)
    message(FATAL_ERROR "Marker not found in ${INPUT}: ${gl_marker}")
endif()
if(app_start LESS 0)
    message(FATAL_ERROR "Marker not found in ${INPUT}: ${app_marker}")
endif()
if(NOT app_start GREATER gl_start)
    message(FATAL_ERROR "Marker order invalid in ${INPUT}: ${app_marker} (${app_start}) must follow ${gl_marker} (${gl_start})")
endif()

string(SUBSTRING "${source}" 0 "${gl_start}" before)
string(SUBSTRING "${source}" "${app_start}" -1 after)

get_filename_component(out_dir "${OUTPUT}" DIRECTORY)
if(NOT "${out_dir}" STREQUAL "")
    file(MAKE_DIRECTORY "${out_dir}")
endif()

file(WRITE "${OUTPUT}" "${before}")
file(APPEND "${OUTPUT}" "${after}")
