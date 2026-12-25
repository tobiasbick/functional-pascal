# [Documentation](../../docs/pascal/program-structure/build/build-source.md#build-configuration)

# Build fpas-bootstrap in FPAS_BOOTSTRAP_DIR with the parent build's file support.
set(layout_sources
    "${CMAKE_CURRENT_SOURCE_DIR}/../fpas/compiler/compiler/source/target/layout.fpas"
    "${CMAKE_CURRENT_SOURCE_DIR}/../fpas/compiler/compiler/source/target/layout/host.fpas")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${layout_sources})
set(layout_constants)
foreach(layout_source IN LISTS layout_sources)
    file(STRINGS "${layout_source}" layout_lines
        REGEX "^[ ]*(Constant|Entry)\\(Name := '[A-Za-z0-9]+', Value := [0-9]+\\)")
    list(APPEND layout_constants ${layout_lines})
endforeach()
if(NOT layout_constants)
    message(FATAL_ERROR "Cannot read the FPAS runtime layout constants")
endif()
set(layout_header "static const struct { const char *name; uint64_t value; } runtime_layout[] = {\n")
foreach(line IN LISTS layout_constants)
    string(REGEX MATCH "Name := '([A-Za-z0-9]+)', Value := ([0-9]+)" matched "${line}")
    set(name "${CMAKE_MATCH_1}")
    string(APPEND layout_header "    {\"${name}\", UINT64_C(${CMAKE_MATCH_2})},\n")
endforeach()
string(APPEND layout_header "};\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/bootstrap_layout.h" CONTENT "${layout_header}")

add_library(fpas_bootstrap_frontend STATIC
    diagnostics.c
    prelude.c
    analysis/callable_origins.c
    analysis/effects.c
    analysis/flow.c
    analysis/worker_math.c
    frontend/annotation_parse.c
    frontend/annotations.c
    frontend/declaration.c
    frontend/directives.c
    frontend/expression.c
    frontend/foreign.c
    frontend/global.c
    frontend/lexer.c
    frontend/names.c
    frontend/parser.c
    frontend/pattern.c
    frontend/routine.c
    frontend/runtime.c
    frontend/statement.c
    frontend/types.c
    frontend/unit.c
    generics/constraints.c
    generics/inference.c
    generics/routines.c
    generics/types.c
    lowering/access.c
    lowering/arguments.c
    lowering/bindings.c
    lowering/bits.c
    lowering/builtin.c
    lowering/call.c
    lowering/captures.c
    lowering/collections.c
    lowering/constants.c
    lowering/emit.c
    lowering/expression.c
    lowering/function.c
    lowering/hint.c
    lowering/inputs.c
    lowering/iteration.c
    lowering/numeric.c
    lowering/operators.c
    lowering/parallel.c
    lowering/patterns/coverage.c
    lowering/patterns/domain.c
    lowering/patterns/emit.c
    lowering/patterns/resolve.c
    lowering/place.c
    lowering/program.c
    lowering/propagation.c
    lowering/reference.c
    lowering/runtime.c
    lowering/reflection/literals.c
    lowering/reflection/lookups.c
    lowering/selection.c
    lowering/statement.c
    output/native.c
    storage/arena.c
    storage/program.c
    storage/strings.c
    storage/types.c
    types/properties.c
)
target_include_directories(fpas_bootstrap_frontend PUBLIC . PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(fpas_bootstrap_frontend PUBLIC fpas_compiler_files PRIVATE fpas_bootstrap_target)
add_executable(fpas-runtime-source output/runtime_driver.c output/runtime_source.c
    output/runtime_instructions.c output/runtime_reachability.c)
target_link_libraries(fpas-runtime-source PRIVATE fpas_bootstrap_frontend fpas_bootstrap_target)
add_executable(fpas-bootstrap main.c)
target_link_libraries(fpas-bootstrap PRIVATE fpas_bootstrap_frontend)
set_target_properties(fpas-bootstrap PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${FPAS_BOOTSTRAP_DIR}"
)
