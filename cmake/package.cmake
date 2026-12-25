# [Documentation](../docs/pascal/program-structure/build/distribution.md#release-archives)

# Package only the files published by this build. The working SDK can contain caches and local files.
function(package_sdk bin destination scratch)
    file(MAKE_DIRECTORY "${destination}" "${scratch}")
    set(manifest "${scratch}/sdk-files.txt")
    set(files ${ARGN})
    list(SORT files)
    foreach(path IN LISTS files)
        if(IS_ABSOLUTE "${path}" OR path MATCHES "(^|/)[.]|[\r\n]" OR
            IS_DIRECTORY "${bin}/${path}" OR IS_SYMLINK "${bin}/${path}" OR NOT EXISTS "${bin}/${path}")
            message(FATAL_ERROR "Invalid SDK archive entry: ${path}")
        endif()
    endforeach()
    string(REPLACE ";" "\n" entries "${files}")
    file(WRITE "${manifest}" "${entries}\n")
    if(CMAKE_HOST_WIN32)
        set(archive "${destination}/fpas-win-x64.zip")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${archive}.new"
            --format=zip "--files-from=${manifest}" WORKING_DIRECTORY "${bin}"
            COMMAND_ERROR_IS_FATAL ANY)
    else()
        # Omit the build account's name, group and numeric IDs from tar headers.
        set(archive "${destination}/fpas-linux-x64.tar.gz")
        execute_process(COMMAND tar --create --gzip --numeric-owner --owner=0 --group=0
            --no-recursion "--file=${archive}.new" "--files-from=${manifest}"
            WORKING_DIRECTORY "${bin}" COMMAND_ERROR_IS_FATAL ANY)
    endif()
    file(RENAME "${archive}.new" "${archive}")
    message(STATUS "Created SDK archive ${archive}")
endfunction()
