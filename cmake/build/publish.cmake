# [Documentation](../../docs/pascal/program-structure/build/build-source.md#build-driver)

include("${CMAKE_CURRENT_LIST_DIR}/standard.cmake")

# Assemble a complete SDK away from bin. Only publish after every producer succeeds.
function(fpas_publish)
    set(sdk "${build}/sdk")
    file(MAKE_DIRECTORY "${sdk}/runtime" "${sdk}/std" "${sdk}/docs")
    get_filename_component(cui_name "${CUI_LIBRARY}" NAME)
    set(files "${exe}" "${cui_name}" LICENSE.md "runtime/${archive}")
    configure_file("${COMPILER}" "${sdk}/${exe}" COPYONLY)
    configure_file("${CUI_LIBRARY}" "${sdk}/${cui_name}" COPYONLY)
    configure_file("${repository}/LICENSE.md" "${sdk}/LICENSE.md" COPYONLY)
    configure_file("${RUNTIME_ARCHIVE}" "${sdk}/runtime/${archive}" COPYONLY)
    fpas_unit_identity("${sdk}/${exe}" "${unit_key}")
    list(APPEND files "${exe}.units")
    foreach(source IN ITEMS third-party/cui/web/cui-wasm32.wasm src/web/index.html
            src/web/avatar.mjs src/web/file-access.mjs src/web/file-save.mjs
            src/web/transfer.mjs src/web/jobs.mjs src/web/worker.mjs
            src/web/files.mjs src/web/core.mjs src/web/input.mjs src/web/numbers.mjs
            src/web/host.mjs src/web/webgl.mjs src/web/shaders.mjs
            src/web/widgets/accessibility.mjs src/web/widgets/actions.mjs src/web/widgets/announcements.mjs
            src/web/widgets/boards.mjs src/web/widgets/calendar.mjs src/web/widgets/charts.mjs
            src/web/widgets/choices.mjs src/web/widgets/collections.mjs src/web/widgets/controls.mjs
            src/web/widgets/conversation.mjs src/web/widgets/dates.mjs src/web/widgets/desktop.mjs
            src/web/widgets/developer.mjs src/web/widgets/diagnostics.mjs src/web/widgets/disclosure.mjs
            src/web/widgets/documents.mjs src/web/widgets/drawing.mjs src/web/widgets/emoji.mjs
            src/web/widgets/feedback.mjs src/web/widgets/fields.mjs src/web/widgets/formatting.mjs
            src/web/widgets/gestures.mjs src/web/widgets/grid-navigation.mjs src/web/widgets/grid.mjs
            src/web/widgets/keyframes.mjs src/web/widgets/media.mjs src/web/widgets/motion.mjs
            src/web/widgets/palette.mjs src/web/widgets/parts.mjs src/web/widgets/pictures.mjs
            src/web/widgets/planning.mjs src/web/widgets/properties.mjs src/web/widgets/slides.mjs
            src/web/widgets/social.mjs src/web/widgets/storage.mjs src/web/widgets/studio.mjs)
        string(REGEX REPLACE "^(src/web/|third-party/cui/web/)" "" name "${source}")
        configure_file("${repository}/${source}" "${sdk}/web/${name}" COPYONLY)
        list(APPEND files "web/${name}")
    endforeach()
    foreach(license IN LISTS THIRD_PARTY_LICENSES)
        get_filename_component(name "${license}" NAME)
        configure_file("${license}" "${sdk}/LICENSE/${name}" COPYONLY)
        list(APPEND files "LICENSE/${name}")
    endforeach()
    foreach(source IN LISTS std_files runtime_files)
        string(REGEX REPLACE "^src/fpas/" "" path "${source}")
        configure_file("${repository}/${source}" "${sdk}/${path}" COPYONLY)
        list(APPEND files "${path}")
    endforeach()
    set(docs docs/language.md)
    foreach(guide IN LISTS GUIDES)
        string(REGEX REPLACE "=.*" "" name "${guide}")
        list(APPEND docs "docs/${name}.md")
    endforeach()
    list(APPEND files ${docs} std/std.fplib)
    list(SORT files)
    fpas_read("${state}/staged-files" staged)
    foreach(old IN LISTS staged)
        if(NOT old IN_LIST files)
            fpas_remove("${sdk}" "${old}")
        endif()
    endforeach()
    fpas_save("${state}/staged-files" "${files}")

    set(driver "${sdk}/${exe}" --std-root "${sdk}/std" --progress off)
    fpas_standard()
    fpas_current(valid guides "${guide_key}" "${sdk}" ${docs})
    if(NOT valid)
        set(generator "${build}/generate-sdk-docs${FPAS_TARGET_SUFFIX}")
        fpas_run("Compile guide generator" ${driver} build --cache-dir "${build}/docs-cache"
            "${repository}/tools/sdk-docs/generate.fpasproj" "${generator}")
        fpas_run("Generate offline guides" "${generator}" "${repository}" "${sdk}/docs" ${GUIDES})
        fpas_record(guides "${guide_key}" "${sdk}" ${docs})
    endif()

    fpas_check_inputs()
    if(task STREQUAL "dist")
        fpas_package("${sdk}" ${files})
    endif()
    file(LOCK "${repository}/.bootstrap/publish.lock" GUARD FUNCTION TIMEOUT 180)
    fpas_install("${sdk}" ${files})
    message(STATUS "Published ${target} SDK to bin")
endfunction()
