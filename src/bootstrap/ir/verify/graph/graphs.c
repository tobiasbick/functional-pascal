/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/graph/graphs.h"
#include "verify/layout/types.h"

#include <stdlib.h>

static FpasDiagnostic graph_error(FpasCode code, size_t function, const char *message, const char *limit)
{
    return (FpasDiagnostic){code, function, FPAS_NO_INSTRUCTION, message, limit};
}

static FpasDiagnostic invalid(size_t function, const char *message)
{
    return graph_error(FPAS_INVALID_PROGRAM, function, message, NULL);
}

static const FpasSignature *node_signature(const FpasProgram *program, const FpasGraphNode *node)
{
    return &program->types[program->functions[node->function].signature].as.callable;
}

typedef enum { UNVISITED, VISITING, CHECKED } VisitState;

typedef struct {
    uint32_t parent;
    uint32_t next_argument;
    VisitState state;
} GraphVisit;

/* Walk dependencies with an explicit stack threaded through the visit table. */
static uint32_t find_cycle(const FpasGraph *graph, GraphVisit *visits)
{
    for (uint32_t root = 0; root < graph->node_count; ++root) {
        if (visits[root].state != UNVISITED) {
            continue;
        }
        uint32_t current = root;
        visits[root] = (GraphVisit){.parent = FPAS_NONE, .state = VISITING};
        while (current != FPAS_NONE) {
            GraphVisit *visit = &visits[current];
            const FpasGraphNode *node = &graph->nodes[current];
            if (visit->next_argument == node->argument_count) {
                visit->state = CHECKED;
                current = visit->parent;
                continue;
            }
            FpasGraphArgument argument = node->arguments[visit->next_argument++];
            if (argument.kind != FPAS_GRAPH_NODE_RESULT) {
                continue;
            }
            GraphVisit *dependency = &visits[argument.index];
            if (dependency->state == VISITING) {
                return current;
            }
            if (dependency->state == UNVISITED) {
                *dependency = (GraphVisit){.parent = current, .state = VISITING};
                current = argument.index;
            }
        }
    }
    return FPAS_NONE;
}

static FpasDiagnostic verify_graph(const FpasProgram *program, const FpasGraph *graph,
                                    const uint8_t *layouts, size_t *work)
{
    if (graph->node_count == 0 || graph->nodes == NULL ||
        (graph->capture_count != 0 && graph->capture_types == NULL)) {
        return invalid(FPAS_NO_INDEX, "Invalid parallel graph descriptor");
    }
    size_t available = FPAS_METADATA_LIMIT - program->type_count;
    if (graph->node_count > available / sizeof(GraphVisit)) {
        return graph_error(FPAS_INVALID_IMAGE, FPAS_NO_INDEX, "Could not allocate graph verifier state", "metadata");
    }
    if (graph->capture_count > *work || graph->node_count > (*work - graph->capture_count) / 3) {
        return graph_error(FPAS_INVALID_IMAGE, FPAS_NO_INDEX, "Graph verification work limit exhausted", "verification");
    }
    *work -= graph->capture_count + (size_t)graph->node_count * 3;
    for (uint32_t index = 0; index < graph->capture_count; ++index) {
        FpasTypeId type = graph->capture_types[index];
        if (!fpas_verify_value_type(program, type) || fpas_layout_owns(layouts, type)) {
            return invalid(FPAS_NO_INDEX, "Graph captures must have ordinary value types");
        }
    }
    for (uint32_t index = 0; index < graph->node_count; ++index) {
        const FpasGraphNode *node = &graph->nodes[index];
        if (node->name >= program->string_count || !program->strings[node->name].usable_name ||
            node->function >= program->function_count ||
            (node->argument_count != 0 && node->arguments == NULL)) {
            return invalid(FPAS_NO_INDEX, "Invalid graph node descriptor");
        }
        const FpasSignature *signature = node_signature(program, node);
        if ((program->functions[node->function].flags & FPAS_FUNCTION_RUNTIME) != 0) {
            return invalid(node->function, "A graph node cannot be a runtime routine");
        }
        if (program->functions[node->function].capture_count != 0 ||
            signature->parameter_count != node->argument_count ||
            signature->result_type == FPAS_TYPE_VOID || fpas_layout_owns(layouts, signature->result_type)) {
            return invalid(node->function, "A graph node needs a capture-free function with a matching argument count and an ordinary result");
        }
    }
    for (uint32_t index = 0; index < graph->node_count; ++index) {
        const FpasGraphNode *node = &graph->nodes[index];
        const FpasSignature *signature = node_signature(program, node);
        if (node->argument_count > *work / 2) {
            return graph_error(FPAS_INVALID_IMAGE, node->function, "Graph verification work limit exhausted", "verification");
        }
        *work -= (size_t)node->argument_count * 2;
        for (uint32_t slot = 0; slot < node->argument_count; ++slot) {
            FpasGraphArgument argument = node->arguments[slot];
            FpasTypeId type;
            if (argument.kind == FPAS_GRAPH_CAPTURE && argument.index < graph->capture_count) {
                type = graph->capture_types[argument.index];
            } else if (argument.kind == FPAS_GRAPH_NODE_RESULT && argument.index < graph->node_count) {
                type = node_signature(program, &graph->nodes[argument.index])->result_type;
            } else {
                return invalid(node->function, "Graph argument reference is out of range");
            }
            if (fpas_parameter_mode(signature, slot) != FPAS_MODE_VALUE || type != signature->parameter_types[slot]) {
                return invalid(node->function, "Graph argument must match the node's value parameter type");
            }
        }
    }

    GraphVisit *visits = calloc(graph->node_count, sizeof(*visits));
    if (visits == NULL) {
        return graph_error(FPAS_INVALID_IMAGE, FPAS_NO_INDEX, "Could not allocate graph verifier state", "metadata");
    }
    uint32_t cycle = find_cycle(graph, visits);
    free(visits);
    if (cycle != FPAS_NONE) {
        return invalid(graph->nodes[cycle].function, "Parallel graph contains a dependency cycle");
    }
    return (FpasDiagnostic){.function = FPAS_NO_INDEX, .instruction = FPAS_NO_INSTRUCTION};
}

FpasDiagnostic fpas_verify_graphs(const FpasProgram *program, const uint8_t *layouts, size_t *work)
{
    for (size_t index = 0; index < program->graph_count; ++index) {
        FpasDiagnostic result = verify_graph(program, &program->graphs[index], layouts, work);
        if (result.code != FPAS_OK) {
            return result;
        }
    }
    return (FpasDiagnostic){.function = FPAS_NO_INDEX, .instruction = FPAS_NO_INSTRUCTION};
}

static bool fits_window(const FpasFunction *function, uint32_t base, uint32_t count)
{
    return count == 0 ? base == 0 :
           base <= function->register_count && count <= function->register_count - base;
}

static bool matches_value(const FpasFunction *function, uint32_t reg, FpasTypeId type)
{
    return function->register_types[reg] == type && fpas_register_role(function, reg) == FPAS_ROLE_VALUE;
}

const char *fpas_verify_graph_instruction(const FpasProgram *program, const FpasFunction *function,
                                            FpasInstruction instruction)
{
    if (instruction.a >= program->graph_count) {
        return "RUN_GRAPH index is out of range";
    }
    if (instruction.d > 100) {
        return "RUN_GRAPH CPU percentage is out of range";
    }
    const FpasGraph *graph = &program->graphs[instruction.a];
    if (!fits_window(function, instruction.b, graph->capture_count) ||
        !fits_window(function, instruction.c, graph->node_count)) {
        return "RUN_GRAPH capture or result window is out of range";
    }
    for (uint32_t index = 0; index < graph->capture_count; ++index) {
        if (!matches_value(function, instruction.b + index, graph->capture_types[index])) {
            return "RUN_GRAPH capture register does not match the graph capture type";
        }
    }
    for (uint32_t index = 0; index < graph->node_count; ++index) {
        FpasTypeId type = node_signature(program, &graph->nodes[index])->result_type;
        if (!matches_value(function, instruction.c + index, type)) {
            return "RUN_GRAPH result register does not match the graph node result type";
        }
    }
    return NULL;
}
