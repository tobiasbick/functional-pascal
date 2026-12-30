# [Documentation](../../docs/pascal/program-structure/build/build-source.md#build-driver)

include("${CMAKE_CURRENT_LIST_DIR}/imports.cmake")

fpas_sources(std_files src/fpas/std/*.fpas src/fpas/std/*.fpasm src/fpas/std/*.workspace src/fpas/std/*.fpasproj)
set(manifests ${std_files})
list(FILTER manifests EXCLUDE REGEX "[.]fpasm?$")
fpas_sources(runtime_files src/fpas/runtime/*.fpas)
fpas_sources(compiler_files src/fpas/compiler/*.fpas src/fpas/compiler/*.fpasm src/fpas/compiler/*.fpasproj)
fpas_sources(native_files src/bootstrap/*.c src/bootstrap/*.h src/bootstrap/CMakeLists.txt)
list(FILTER native_files EXCLUDE REGEX "^src/bootstrap/gui/")
list(APPEND native_files cmake/native.cmake cmake/native-target.cmake cmake/runtime-contracts.cmake
    cmake/embed-binary.cmake)
if(CMAKE_HOST_WIN32)
    list(APPEND native_files cmake/native-msvc.cmake cmake/msvc-crt-imports.txt)
endif()
fpas_sources(cui_files src/bootstrap/gui/* third-party/cui/* src/web/*)
list(APPEND cui_files cmake/cui.cmake cmake/cui-core.cmake)
fpas_sources(build_files cmake/*.cmake cmake/*.txt)
list(APPEND build_files CMakeLists.txt)
fpas_sources(guide_files tools/sdk-docs/*.fpas tools/sdk-docs/*.fpasproj docs/pascal/agents/*.md)
foreach(guide IN LISTS GUIDES)
    string(REGEX REPLACE "^[^=]*=" "" path "${guide}")
    list(APPEND guide_files "docs/pascal/${path}")
endforeach()

fpas_digest(std_key "${repository}" ${std_files})
fpas_digest(compiler_key "${repository}" ${compiler_files})
fpas_digest(runtime_key "${repository}" ${runtime_files})
fpas_digest(build_key "${repository}" ${build_files})
fpas_digest(cui_key "${repository}" ${cui_files})
fpas_digest(guide_key "${repository}" ${guide_files})
fpas_digest(native_key "${repository}" ${native_files}
    src/fpas/compiler/bootstrap.fpas
    src/fpas/compiler/compiler/source/runtimecontracts.fpas
    src/fpas/compiler/compiler/source/target/layout.fpas
    src/fpas/compiler/compiler/source/target/layout/host.fpas)
fpas_digest(license_key "${repository}" LICENSE.md)
foreach(input std compiler runtime build cui guide native license)
    if(${input}_key STREQUAL "missing")
        message(FATAL_ERROR "Missing or redirected ${input} input")
    endif()
endforeach()

# Discard an in-flight build if the working sources changed while a producer ran.
function(fpas_check_inputs)
    set(before "${compiler_key}:${std_key}:${runtime_key}:${native_key}:${build_key}:${cui_key}:${guide_key}:${license_key}")
    include("${repository}/cmake/build/inputs.cmake")
    set(after "${compiler_key}:${std_key}:${runtime_key}:${native_key}:${build_key}:${cui_key}:${guide_key}:${license_key}")
    if(NOT before STREQUAL after)
        message(FATAL_ERROR "Build inputs changed during this run. Run the command again.")
    endif()
endfunction()

# Keep the compiler executable identity exact for receipts. Give unit caches
# narrower producer keys only for changes outside the compilation pipeline.
function(fpas_producers)
    fpas_imports(compiler_std "${repository}" ${compiler_files})
    fpas_digest(imports "${repository}" ${compiler_std})
    set(engine ${compiler_files})
    list(FILTER engine EXCLUDE REGEX
        "/compiler/cli/(docs/|refactor/|commands/(browse/|editing/|sdk/|transform/|(cacheoutput|initproject|lint|lintbaseline)[.]fpas$))")
    set(backend ${engine})
    list(FILTER backend INCLUDE REGEX "/compiler/(backend|lowering|source|ssa)/")
    list(REMOVE_ITEM engine ${backend})
    fpas_digest(frontend "${repository}" ${engine})
    fpas_digest(codegen "${repository}" ${backend})
    fpas_digest(format "${repository}"
        src/fpas/compiler/compiler/workspace/fpunit.fpas
        src/fpas/compiler/compiler/workspace/fplib.fpas
        src/fpas/compiler/compiler/workspace/sdkindex.fpas)
    string(SHA256 abi "${target}:${runtime_key}:${native_key}")
    string(SHA256 producer "units-v1:${abi}:${codegen}:${frontend}:${format}:${imports}")
    string(SHA256 program "${producer}:${compiler_key}")
    set(unit_key "${producer}" PARENT_SCOPE)
    set(compiler_std "${compiler_std}" PARENT_SCOPE)
    set(program_key "${program}" PARENT_SCOPE)
endfunction()
