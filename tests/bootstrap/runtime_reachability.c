/* [Documentation](../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "output/runtime_internal.h"

#include <stdlib.h>

/* Exercise the runtime writer's control-flow analysis with a recursive call, a callback,
 * a replaceable binding, a non-returning helper, and an unused routine.
 */
int main(void)
{
    static const FpasInstruction code[] = {
        {.opcode = FPAS_OP_CALL, .b = 1},
        {.opcode = FPAS_OP_RUNTIME_CALLBACK, .b = 2},
        {.opcode = FPAS_OP_CALL, .b = 3},
        {.opcode = FPAS_OP_CALL, .b = 4},
        {.opcode = FPAS_OP_CALL, .b = 5},
        {.opcode = FPAS_OP_RETURN_VOID},

        {.opcode = FPAS_OP_BRANCH, .b = 1, .c = 3},
        {.opcode = FPAS_OP_CALL, .b = 1},
        {.opcode = FPAS_OP_JUMP, .a = 3},
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_RAW_ABORT},

        {.opcode = FPAS_OP_JUMP, .a = 0},
        {.opcode = FPAS_OP_RAW_ABORT},
        {.opcode = FPAS_OP_CALL, .b = 6},
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_RETURN_VOID}
    };
    static const FpasFunction functions[] = {
        {.first_instruction = 0, .instruction_count = 6},
        {.first_instruction = 6, .instruction_count = 5},
        {.first_instruction = 11, .instruction_count = 1},
        {.first_instruction = 12, .instruction_count = 1,
         .flags = FPAS_FUNCTION_RUNTIME | (FPAS_RUNTIME_ENTRY_OWNER_ATTACH << FPAS_RUNTIME_ENTRY_SHIFT)},
        {.first_instruction = 13, .instruction_count = 2},
        {.first_instruction = 15, .instruction_count = 1},
        {.first_instruction = 16, .instruction_count = 1}
    };
    const FpasProgram program = {
        .instructions = code, .instruction_count = sizeof(code) / sizeof(*code),
        .functions = functions, .function_count = sizeof(functions) / sizeof(*functions)
    };
    SourceRoutine routines[7] = {
        [0] = {.required = true}, [3] = {.required = true},
        [6] = {.required = true, .terminal = true}
    };
    bool live[sizeof(code) / sizeof(*code)] = {false};
    if (!fpn_source_reachability(&program, routines, live))
        return EXIT_FAILURE;
    for (size_t i = 0; i < program.instruction_count; ++i) {
        bool expected = i != 4 && i != 5 && i != 10 && i != 14 && i != 15;
        if (live[i] != expected) {
            fprintf(stderr, "Unexpected reachability at instruction %zu\n", i);
            return EXIT_FAILURE;
        }
    }
    for (size_t i = 0; i < program.function_count; ++i) {
        if (routines[i].required != (i != 5) || routines[i].returns != (i == 1)) {
            fprintf(stderr, "Unexpected reachability for routine %zu\n", i);
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
