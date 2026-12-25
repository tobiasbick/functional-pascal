/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "output/runtime_internal.h"
#include "ir/runtime_entries.h"

#include <stdlib.h>

typedef struct {
    uint32_t function, pc;
    size_t next;
} Step;

typedef struct {
    const FpasProgram *program;
    bool *live;
    Step *queue;
    size_t count;
} Flow;

/* Verified routines have disjoint instruction spans. Each instruction enters the queue once. */
static void enqueue(Flow *flow, uint32_t function, uint32_t pc)
{
    const FpasFunction *fn = &flow->program->functions[function];
    if (pc >= fn->instruction_count)
        return;
    size_t index = fn->first_instruction + (size_t)pc;
    if (!flow->live[index]) {
        flow->live[index] = true;
        flow->queue[flow->count++] = (Step){function, pc, 0};
    }
}

/* A recursive call can resume only after some path reaches a return without that call. */
static void resume(Flow *flow, SourceRoutine *routine)
{
    if (routine->terminal || routine->returns)
        return;
    routine->returns = true;
    while (routine->waiting) {
        Step call = flow->queue[routine->waiting - 1];
        routine->waiting = call.next;
        enqueue(flow, call.function, call.pc + 1);
    }
}

bool fpn_source_reachability(const FpasProgram *program, SourceRoutine *routines, bool *live)
{
    if (program->instruction_count > SIZE_MAX / sizeof(Step))
        return false;
    Flow flow = {program, live, calloc(program->instruction_count, sizeof(Step)), 0};
    if (!flow.queue)
        return false;
    for (uint32_t i = 0; i < program->function_count; ++i)
        if (routines[i].required)
            enqueue(&flow, i, 0);

    for (size_t i = 0; i < flow.count; ++i) {
        Step *step = &flow.queue[i];
        uint32_t id = step->function, pc = step->pc;
        FpasInstruction op = program->instructions[program->functions[id].first_instruction + pc];
        switch (op.opcode) {
        case FPAS_OP_RETURN: case FPAS_OP_RETURN_VOID:
            resume(&flow, &routines[id]);
            continue;
        case FPAS_OP_RAW_ABORT:
            continue;
        case FPAS_OP_JUMP:
            enqueue(&flow, id, op.a);
            continue;
        case FPAS_OP_BRANCH:
            enqueue(&flow, id, op.b);
            enqueue(&flow, id, op.c);
            continue;
        case FPAS_OP_CALL: case FPAS_OP_RUNTIME_CALLBACK: {
            /* A binding can be replaced at run time. Its implementation is a separate root. */
            if (fpas_function_entry(program->functions[op.b].flags))
                break;
            SourceRoutine *target = &routines[op.b];
            target->required = true;
            enqueue(&flow, op.b, 0);
            if (op.opcode == FPAS_OP_CALL && !target->returns) {
                step->next = target->waiting;
                target->waiting = i + 1;
                continue;
            }
            break;
        }
        default:
            break;
        }
        enqueue(&flow, id, pc + 1);
    }
    free(flow.queue);
    return true;
}
