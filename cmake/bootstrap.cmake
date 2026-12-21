# [Documentation](../docs/pascal/program-structure/build-source.md#compiler-and-sdk-publication)

# Publish the native compiler and its SDK.
cmake_minimum_required(VERSION 3.20)
get_filename_component(repository "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

if(NOT EXISTS "${RUNTIME_SOURCES}/runtime.fpas" OR IS_DIRECTORY "${RUNTIME_SOURCES}/runtime.fpas")
    message(FATAL_ERROR "Cannot publish the runtime source entry: ${RUNTIME_SOURCES}/runtime.fpas")
endif()

# Use the archive beside the compiler at each stage. A runtime override would rebuild it.
unset(ENV{FPAS_RUNTIME_ROOT})
if(DISTRIBUTION)
    # Check both outputs before touching the installed SDK.
    function(require_identical artifact original rebuilt)
        execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files "${original}" "${rebuilt}"
            RESULT_VARIABLE status)
        if(NOT status STREQUAL "0")
            message(FATAL_ERROR "Self-build mismatch for ${artifact}. SDK publication stopped.\n${original}\n${rebuilt}")
        endif()
    endfunction()

    get_filename_component(build_dir "${COMPILER}" DIRECTORY)
    get_filename_component(archive_name "${RUNTIME_ARCHIVE}" NAME)
    get_filename_component(compiler_name "${COMPILER}" NAME)
    set(stage "${build_dir}/self-host")
    file(REMOVE_RECURSE "${stage}")
    configure_file("${COMPILER}" "${stage}/${compiler_name}" COPYONLY)
    file(COPY "${RUNTIME_SOURCES}/" DESTINATION "${stage}/runtime" FILES_MATCHING PATTERN "*.fpas")
    set(driver "${stage}/${compiler_name}" --std-root "${STANDARD_SOURCES}" --progress off)
    set(rebuilt_runtime "${stage}/runtime/${archive_name}")
    set(rebuilt_compiler "${stage}/rebuilt-${compiler_name}")

    message(STATUS "Rebuilding the runtime from FPAS sources")
    execute_process(COMMAND ${driver} runtime build --force COMMAND_ERROR_IS_FATAL ANY)
    require_identical(runtime "${RUNTIME_ARCHIVE}" "${rebuilt_runtime}")

    message(STATUS "Rebuilding the compiler with the new runtime")
    execute_process(COMMAND ${driver} build --release --cache-max-mb 0 --cache-dir "${stage}/cache"
        "${COMPILER_PROJECT}" "${rebuilt_compiler}" WORKING_DIRECTORY "${repository}"
        COMMAND_ERROR_IS_FATAL ANY)

    require_identical(compiler "${COMPILER}" "${rebuilt_compiler}")
    set(RUNTIME_ARCHIVE "${rebuilt_runtime}")
    set(COMPILER "${rebuilt_compiler}")
    message(STATUS "Runtime and compiler reproduced byte for byte")
endif()

get_filename_component(bin "${OUTPUT}" DIRECTORY)
get_filename_component(compiler_name "${OUTPUT}" NAME)
get_filename_component(prefix "${bin}" DIRECTORY)
file(MAKE_DIRECTORY "${bin}" "${prefix}/.bootstrap")
file(LOCK "${prefix}/.bootstrap/publish.lock" GUARD PROCESS TIMEOUT 180)

get_filename_component(cui_name "${CUI_LIBRARY}" NAME)
set(sdk_files "${compiler_name}" "${cui_name}" LICENSE.md docs/language.md)
configure_file("${repository}/LICENSE.md" "${bin}/LICENSE.md" COPYONLY)
set(published_licenses)
foreach(license IN LISTS THIRD_PARTY_LICENSES)
    get_filename_component(name "${license}" NAME)
    configure_file("${license}" "${bin}/LICENSE/${name}" COPYONLY)
    list(APPEND published_licenses "${name}")
    list(APPEND sdk_files "LICENSE/${name}")
endforeach()

execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CUI_LIBRARY}" "${bin}"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${COMPILER}" "${OUTPUT}"
    COMMAND_ERROR_IS_FATAL ANY)

# Remove a published file without following links outside the installation.
function(remove_published_file root relative_path)
    if(IS_ABSOLUTE "${relative_path}" OR relative_path MATCHES "(^|/)[.][.](/|$)")
        return()
    endif()
    set(path "${root}/${relative_path}")
    if(EXISTS "${path}" AND NOT IS_DIRECTORY "${path}")
        file(REAL_PATH "${path}" actual)
        if(actual STREQUAL path)
            file(REMOVE "${path}")
            get_filename_component(parent "${path}" DIRECTORY)
            while(NOT parent STREQUAL root)
                file(GLOB children "${parent}/*")
                if(children)
                    break()
                endif()
                file(REMOVE_RECURSE "${parent}")
                get_filename_component(parent "${parent}" DIRECTORY)
            endwhile()
        endif()
    endif()
endfunction()

# Publish source files and prune files listed in the previous SDK manifest.
function(publish_sources tree source old_paths)
    set(destination "${bin}/${tree}")
    set(manifest "${prefix}/.bootstrap/installed-${tree}.txt")
    file(GLOB_RECURSE units RELATIVE "${source}" ${ARGN})
    list(FILTER units EXCLUDE REGEX "(^|/)[.]")
    set(previous)
    if(EXISTS "${manifest}")
        file(STRINGS "${manifest}" previous)
    endif()
    foreach(unit IN LISTS units)
        configure_file("${source}/${unit}" "${destination}/${unit}" COPYONLY)
    endforeach()
    foreach(unit IN LISTS previous)
        if(NOT unit IN_LIST units)
            remove_published_file("${destination}" "${unit}")
        endif()
    endforeach()
    string(REPLACE ";" "\n" installed "${units}")
    file(WRITE "${manifest}.new" "${installed}\n")
    file(RENAME "${manifest}.new" "${manifest}")
    if(NOT old_paths STREQUAL "")
        set(${old_paths} ${units} ${previous} PARENT_SCOPE)
    endif()
    list(TRANSFORM units PREPEND "${tree}/")
    set(sdk_files ${sdk_files} ${units} PARENT_SCOPE)
endfunction()

publish_sources(std "${STANDARD_SOURCES}" legacy_std_files
    "${STANDARD_SOURCES}/*.fpas" "${STANDARD_SOURCES}/*.fpasproj" "${STANDARD_SOURCES}/*.workspace")
publish_sources(runtime "${RUNTIME_SOURCES}" "" "${RUNTIME_SOURCES}/*.fpas")
get_filename_component(archive_name "${RUNTIME_ARCHIVE}" NAME)
configure_file("${RUNTIME_ARCHIVE}" "${bin}/runtime/${archive_name}" COPYONLY)
list(APPEND sdk_files "runtime/${archive_name}")

# Keep only the license notices of the shipped third-party components.
file(GLOB stale_licenses RELATIVE "${bin}/LICENSE" "${bin}/LICENSE/*")
foreach(name IN LISTS stale_licenses)
    if(NOT name IN_LIST published_licenses)
        remove_published_file("${bin}/LICENSE" "${name}")
    endif()
endforeach()

foreach(name IN ITEMS fpas fpas.exe fpas-native fpas-native.exe fpas-native.pdb fpas.pdb
    fpas-vm fpas-vm.exe fpas-vm-gui fpas-vm-gui.exe)
    if(NOT name STREQUAL compiler_name)
        file(REMOVE "${bin}/${name}")
    endif()
endforeach()

set(old_std "${prefix}/share/fpas/std")
foreach(unit IN LISTS legacy_std_files)
    remove_published_file("${old_std}" "${unit}")
endforeach()
foreach(dir IN ITEMS "${old_std}" "${prefix}/share/fpas" "${prefix}/share")
    if(NOT IS_DIRECTORY "${dir}")
        continue()
    endif()
    file(REAL_PATH "${dir}" actual)
    if(actual STREQUAL dir)
        file(GLOB children "${dir}/*")
        if(NOT children)
            file(REMOVE_RECURSE "${dir}")
        endif()
    endif()
endforeach()

message(STATUS "Building the standard library index with the published compiler")
execute_process(COMMAND "${OUTPUT}" --std-root "${bin}/std" --progress off
    runtime index "${bin}/std/std.index"
    COMMAND_ERROR_IS_FATAL ANY)
list(APPEND sdk_files "std/std.index")

message(STATUS "Building the prebuilt standard library semantic bundle with the published compiler")
execute_process(COMMAND "${OUTPUT}" --std-root "${bin}/std" --progress off
    runtime std-units "${bin}/std/std.units"
    COMMAND_ERROR_IS_FATAL ANY)
list(APPEND sdk_files "std/std.units")

get_filename_component(std_archive_stem "${RUNTIME_ARCHIVE}" NAME_WE)
set(std_archive_name "${std_archive_stem}.fpstd")
message(STATUS "Building the prebuilt standard library object archive with the published compiler")
execute_process(COMMAND "${OUTPUT}" --std-root "${bin}/std"
    --progress off runtime std-archive "${bin}/std/${std_archive_name}"
    COMMAND_ERROR_IS_FATAL ANY)
list(APPEND sdk_files "std/${std_archive_name}")

message(STATUS "Building the SDK documentation generator with the published compiler")
execute_process(COMMAND "${OUTPUT}" --std-root "${bin}/std"
    --progress off build --cache-dir "${DOC_DIR}/cache" "${DOC_PROJECT}" "${DOC_GENERATOR}"
    COMMAND_ERROR_IS_FATAL ANY)

message(STATUS "Generating the SDK documentation")
file(MAKE_DIRECTORY "${DOC_DIR}")
execute_process(COMMAND "${DOC_GENERATOR}" "${prefix}" "${DOC_DIR}" ${GUIDES}
    COMMAND_ERROR_IS_FATAL ANY)
configure_file("${DOC_DIR}/language.md" "${bin}/docs/language.md" COPYONLY)
foreach(guide IN LISTS GUIDES)
    string(REGEX REPLACE "=.*" "" topic "${guide}")
    configure_file("${DOC_DIR}/${topic}.md" "${bin}/docs/${topic}.md" COPYONLY)
    list(APPEND sdk_files "docs/${topic}.md")
endforeach()
remove_published_file("${bin}/docs" "test-terminal.md")

if(DISTRIBUTION)
    include("${CMAKE_CURRENT_LIST_DIR}/package.cmake")
    package_sdk("${bin}" "${prefix}/build" "${build_dir}" ${sdk_files})
endif()
