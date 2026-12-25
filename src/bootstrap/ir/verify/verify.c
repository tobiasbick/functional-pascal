/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/verify.h"
#include "host/catalog.h"
#include "verify/flow.h"
#include "verify/graph/graphs.h"
#include "verify/instructions/instruction.h"
#include "verify/layout/types.h"

#include <stdlib.h>

FpasDiagnostic fpas_verify_program(const FpasProgram *program, const bool *unresolved)
{
    FpasDiagnostic result = fpas_verify_descriptors(program);
    if (result.code != FPAS_OK) {
        return result;
    }
    result = fpas_verify_host_catalog(program);
    if (result.code != FPAS_OK) {
        return result;
    }
    uint8_t *layouts = NULL;
    result = fpas_verify_type_layouts(program, &layouts);
    if (result.code != FPAS_OK) {
        return result;
    }
    size_t work = (size_t)128 * 1024 * 1024;
    result = fpas_verify_graphs(program, layouts, &work);
    for (size_t index = 0; result.code == FPAS_OK && index < program->function_count; ++index) {
        result = fpas_verify_function(program, index, &work, layouts);
    }
    if (result.code == FPAS_OK) {
        result = fpas_verify_runtime_entries(program);
    }
    if (result.code == FPAS_OK && program->graph_count != 0) {
        result = fpas_verify_graph_effects(program, layouts, &work, unresolved);
    }
    free(layouts);
    return result;
}
