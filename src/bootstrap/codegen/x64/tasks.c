/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md#native-scheduling) */

#include "codegen/x64/x64.h"
#include "runtime/tasks.h"

#include <stdlib.h>

_Static_assert(sizeof(FpnGraph) == 8 && sizeof(FpnGraphNode) == 24, "Native graph layout");

bool fpn_graph_descriptors(FpnCode *code)
{
    if (code->program->graph_count == 0) {
        return true;
    }
    code->graphs = calloc(code->program->graph_count, sizeof(*code->graphs));
    if (code->graphs == NULL) {
        return false;
    }
    for (size_t g = 0; g < code->program->graph_count; ++g) {
        const FpasGraph *graph = &code->program->graphs[g];
        uint32_t edges = 0;
        for (uint32_t i = 0; i < graph->node_count; ++i) {
            if (graph->nodes[i].argument_count > UINT32_MAX - edges) {
                return false;
            }
            edges += graph->nodes[i].argument_count;
        }
        fpn_align(&code->file, _Alignof(FpnGraph));
        const uint32_t header[] = {graph->node_count, edges};
        code->graphs[g] = fpn_append(&code->file, header, sizeof(header));
        uint32_t first = 0;
        for (uint32_t i = 0; i < graph->node_count; ++i) {
            const FpasGraphNode *node = &graph->nodes[i];
            fpn_relative(code, FPN_FUNCTION_OFFSET, node->function);
            int64_t name = (int64_t)code->strings[node->name] - (int64_t)code->file.length;
            fpn_append(&code->file, &name, sizeof(name));
            const uint32_t range[] = {first, node->argument_count};
            fpn_append(&code->file, range, sizeof(range));
            first += node->argument_count;
        }
        for (uint32_t i = 0; i < graph->node_count; ++i) {
            const FpasGraphNode *node = &graph->nodes[i];
            for (uint32_t j = 0; j < node->argument_count; ++j) {
                FpasGraphArgument argument = node->arguments[j];
                FpnGraphEdge edge = {argument.index, argument.kind == FPAS_GRAPH_NODE_RESULT};
                fpn_append(&code->file, &edge, sizeof(edge));
            }
        }
    }
    return !code->file.failed;
}

/* The graph verifier has checked effects. Only dispatch direct compute calls on CPU workers.
 * Host operations and indirect or resource-cleanup calls keep the cooperative execution path. */
static bool cpu_graph(const FpasProgram *program, const FpasGraph *graph)
{
    size_t count = program->function_count;
    if (graph->node_count < 2 || count > SIZE_MAX / sizeof(uint32_t))
        return false;
    bool *seen = calloc(count, sizeof(*seen));
    uint32_t *pending = malloc(count * sizeof(*pending));
    size_t length = 0;
    bool safe = seen && pending;
    for (uint32_t i = 0; safe && i < graph->node_count; ++i) {
        uint32_t id = graph->nodes[i].function;
        if (!seen[id]) {
            seen[id] = true;
            pending[length++] = id;
        }
    }
    for (size_t i = 0; safe && i < length; ++i) {
        const FpasFunction *fn = &program->functions[pending[i]];
        safe = !(fn->flags & FPAS_FUNCTION_RUNTIME);
        for (uint32_t j = 0; safe && j < fn->register_count; ++j)
            safe = fpas_register_role(fn, j) != FPAS_ROLE_OWNER;
        for (uint32_t pc = 0; safe && pc < fn->instruction_count; ++pc) {
            FpasInstruction op = program->instructions[fn->first_instruction + pc];
            switch (op.opcode) {
            case FPAS_OP_CALL:
                if (!seen[op.b]) {
                    seen[op.b] = true;
                    pending[length++] = op.b;
                }
                break;
            case FPAS_OP_CALL_C:
                safe = program->c_imports[op.b].worker_math;
                break;
            case FPAS_OP_CALL_VALUE: case FPAS_OP_HOST_CALL: case FPAS_OP_RUN_GRAPH:
            case FPAS_OP_EXECUTABLE_PATH: case FPAS_OP_ARGUMENTS: case FPAS_OP_PLATFORM: case FPAS_OP_SET_EXIT_CODE:
            case FPAS_OP_GLOBAL_SET: case FPAS_OP_GLOBAL_PLACE:
                safe = false;
                break;
            default:
                safe = op.opcode < FPAS_OP_ALLOC;
                break;
            }
        }
    }
    free(pending);
    free(seen);
    return safe;
}

void fpn_task_instruction(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    if (instruction.opcode == FPAS_OP_RUN_GRAPH) {
        fpn_address(code, ARG0, FPN_DATA, code->graphs[instruction.a]);
        fpn_frame_op(code, 0x8d, ARG1, fpn_slot(function, instruction.b));
        fpn_frame_op(code, 0x8d, ARG2, fpn_slot(function, instruction.c));
        unsigned mode = instruction.d;
        if (!code->requires_serial_tasks && !code->program->debug &&
            cpu_graph(code->program, &code->program->graphs[instruction.a]))
            mode |= FPN_TASK_CPU;
        fpn_imm(code, ARG3, mode);
        fpn_call_import(code, FPN_run_graph);
        return;
    }
    const FpasTypeDescriptor *array = fpn_type(code, function->register_types[instruction.a]);
    FpasTypeId element = fpn_storage_type(code, array->as.element);
    fpn_frame_op(code, 0x8b, ARG0, fpn_slot(function, instruction.b));
    fpn_frame_op(code, 0x8b, ARG1, fpn_slot(function, instruction.c));
    unsigned mode = fpn_managed_type(code, element) | FPN_TASK_GENERATE;
    if (element <= FPAS_TYPE_CHAR)
        mode |= (unsigned)element << 16;
    if (!code->requires_serial_tasks && !code->program->debug)
        mode |= FPN_TASK_CPU;
    fpn_imm(code, ARG2, mode);
    fpn_call_import(code, FPN_run_batch);
    fpn_frame_op(code, 0x89, RAX, fpn_slot(function, instruction.a));
}
