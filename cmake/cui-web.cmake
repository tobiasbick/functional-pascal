# [Documentation](../docs/pascal/program-structure/compiler/web.md)

cmake_minimum_required(VERSION 3.20)
find_program(CLANG NAMES clang-21 clang REQUIRED)
find_program(WASM_LD NAMES wasm-ld-21 wasm-ld REQUIRED)
get_filename_component(repo "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(work "${repo}/.temp-data/cui-web")
set(cui "${repo}/third-party/cui")
set(INPUT "${cui}/upstream/cui.c")
set(OUTPUT "${work}/cui_core.c")
include("${CMAKE_CURRENT_LIST_DIR}/cui-core.cmake")

# Route activation of nested CUI controls through the browser adapter.
# Keep the declaration and all callers intact in the generated translation unit.
set(interact "cui_interact cui__interact(cui_ctx *ui, cui_id id, int flags) {")
file(READ "${OUTPUT}" core)
string(FIND "${core}" "${interact}" definition)
if(definition LESS 0)
    message(FATAL_ERROR "Missing CUI interaction definition")
endif()
string(REPLACE "${interact}" "static cui_interact web_interact(cui_ctx *ui, cui_id id, int flags) {"
    core "${core}")
# Route both the standalone browser and the modal picker through the same list.
set(browser "cui_file_browser_result cui_file_browser_ex(")
string(FIND "${core}" "${browser}" definition)
if(definition LESS 0)
    message(FATAL_ERROR "Missing CUI file browser definition")
endif()
string(REPLACE "${browser}" "static cui_file_browser_result web_browser(" core "${core}")
file(WRITE "${OUTPUT}" "${core}")

set(flags --target=wasm32 -std=c11 -O2 -mbulk-memory -mnontrapping-fptoint -msign-ext
    -mno-simd128 -fno-stack-protector -fno-exceptions -ffunction-sections -fdata-sections
    -DNDEBUG -DCUI_NO_APP -isystem "${cui}/web/shim/include" -I "${cui}/upstream")

function(compile source object)
    execute_process(COMMAND "${CLANG}" ${flags} ${ARGN} -c "${source}" -o "${object}.o"
        WORKING_DIRECTORY "${work}" COMMAND_ERROR_IS_FATAL ANY)
endfunction()

compile("${repo}/src/web/widgets.c" core -I "${work}")
compile("${cui}/web/shim/libc.c" libc -fno-builtin)
compile("${repo}/src/web/bridge.c" bridge -Wall -Wextra -Werror)
compile("${repo}/tests/native/wasm/caller.c" caller -fno-builtin -fPIC)
set(link --no-entry --gc-sections --strip-all)
execute_process(COMMAND "${WASM_LD}" ${link} --export-table --growable-table
    --export-all --export=realloc --export=strlen --export=memcpy --export=malloc --export=free --export=calloc -z stack-size=4194304
    --initial-memory=8388608 --max-memory=268435456 bridge.o core.o libc.o -o cui-wasm32.wasm
    WORKING_DIRECTORY "${work}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${WASM_LD}" ${link} --experimental-pic --shared --allow-undefined
    --import-memory --import-table caller.o -o caller.wasm
    WORKING_DIRECTORY "${work}" COMMAND_ERROR_IS_FATAL ANY)
if(UPDATE_CUI_WEB)
    configure_file("${work}/cui-wasm32.wasm" "${cui}/web/cui-wasm32.wasm" COPYONLY)
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files "${work}/cui-wasm32.wasm"
    "${cui}/web/cui-wasm32.wasm" COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "Verified the CUI web module in ${work}")
