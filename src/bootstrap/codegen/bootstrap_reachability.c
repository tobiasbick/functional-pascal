/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/work.h"

bool fpn_bootstrap_reachability(const FpnReachabilityWork *work)
{
    const FpasProgram *program = work->program;
    size_t function_count = program->function_count;
    size_t *queue = work->queue;
    bool *visited = work->visited;
    queue[0] = program->entry;
    visited[queue[0]] = true;
    size_t count = 1;
    for (size_t index = 0; index < function_count; ++index) {
        uint32_t entry = fpas_function_entry(program->functions[index].flags);
        if (entry != 0)
            *work->effects |= 4; /* User-bound runtime entry. */
        if (entry != 0 && (entry != FPAS_RUNTIME_ENTRY_DEBUG_SESSION || program->debug) && !visited[index]) {
            visited[index] = true;
            queue[count++] = index;
        }
    }
    for (size_t i = 0; i < program->global_count; ++i) {
        uint32_t next = program->globals[i].initializer;
        if (!visited[next]) {
            visited[next] = true;
            queue[count++] = next;
        }
    }
    for (size_t read = 0; read < count; ++read) {
        const FpasFunction *function = &program->functions[queue[read]];
        for (uint32_t pc = 0; pc < function->instruction_count; ++pc) {
            FpasInstruction instruction = program->instructions[function->first_instruction + pc];
            if (instruction.opcode == FPAS_OP_RUN_GRAPH) {
                const FpasGraph *graph = &program->graphs[instruction.a];
                *work->effects |= 1;
                for (uint32_t node = 0; node < graph->node_count; ++node) {
                    uint32_t next = graph->nodes[node].function;
                    if (!visited[next]) {
                        visited[next] = true;
                        queue[count++] = next;
                    }
                }
            } else if (instruction.opcode == FPAS_OP_GENERATE_PARALLEL) {
                *work->effects |= 1;
            } else if (instruction.opcode == FPAS_OP_CALL_C && !(function->flags & FPAS_FUNCTION_RUNTIME) &&
                       !program->c_imports[instruction.b].worker_math) {
                *work->effects |= 4;
            } else if (instruction.opcode == FPAS_OP_GLOBAL_PLACE) {
                *work->effects |= 2;
            }
            uint32_t next = FPAS_NONE;
            if (instruction.opcode == FPAS_OP_CALL || instruction.opcode == FPAS_OP_MAKE_CLOSURE ||
                instruction.opcode == FPAS_OP_RUNTIME_CALLBACK) {
                next = instruction.b;
            } else if (instruction.opcode == FPAS_OP_MAKE_AGGREGATE) {
                const FpasTypeDescriptor *layout = fpas_type_descriptor(program->types, program->type_count,
                                                                    function->register_types[instruction.a]);
                if (fpas_owned_record(layout)) {
                    next = layout->as.record.release_index - 1;
                }
            }
            if (next != FPAS_NONE && !visited[next]) {
                visited[next] = true;
                queue[count++] = next;
            }
        }
    }
    return true;
}
