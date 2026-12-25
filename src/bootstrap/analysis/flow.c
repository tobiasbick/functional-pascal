/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#analysis) */

#include "analysis/analysis.h"
#include "diagnostic_codes.h"

typedef struct {
    Id function, at;
} Point;

typedef struct {
    bool *seen;
    bool returns;
    VECTOR(Point) waiting;
} RoutineFlow;

typedef struct {
    Compiler *c;
    Function **functions;
    RoutineFlow *routines;
    VECTOR(Point) pending;
} Flow;

static void enqueue(Flow *flow, Id function, Id at)
{
    bool *seen = flow->routines[function].seen;
    if (at < flow->functions[function]->code.count && !seen[at]) {
        seen[at] = true;
        PUSH(flow->c, flow->pending, ((Point){function, at}));
    }
}

static void branch(Flow *flow, Point point, FpasInstruction step)
{
    /* Each literal gets a fresh register. A join writes its result with COPY. */
    if (point.at > 0) {
        FpasInstruction load = flow->functions[point.function]->code.data[point.at - 1];
        if (load.opcode == FPAS_OP_LOAD_CONST && load.a == step.a) {
            FpasConstant value = flow->c->constants.data[load.b];
            if (value.type == TY_BOOL) {
                enqueue(flow, point.function, value.value.low ? step.b : step.c);
                return;
            }
        }
    }
    enqueue(flow, point.function, step.b);
    enqueue(flow, point.function, step.c);
}

/* Resume each blocked call once, when its callee first reaches a return. */
static void resume_callers(Flow *flow, RoutineFlow *callee)
{
    if (callee->returns)
        return;
    callee->returns = true;
    for (Id i = 0; i < callee->waiting.count; ++i) {
        Point next = callee->waiting.data[i];
        enqueue(flow, next.function, next.at);
    }
}

void verify_returns(Compiler *c, Function **functions, Id count)
{
    RoutineFlow *routines = allocate(c, count, sizeof(*routines));
    Flow flow = {.c = c, .functions = functions, .routines = routines};
    for (Id i = 0; i < count; ++i) {
        Id size = functions[i]->code.count;
        routines[i].returns = size == 0;
        if (size) {
            routines[i].seen = allocate(c, size, sizeof(bool));
            enqueue(&flow, i, 0);
        }
    }

    while (flow.pending.count) {
        Point point = flow.pending.data[--flow.pending.count];
        Id id = point.function;
        FpasInstruction step = functions[id]->code.data[point.at];
        switch (step.opcode) {
        case FPAS_OP_RETURN: case FPAS_OP_RETURN_VOID:
            resume_callers(&flow, &routines[id]);
            break;
        case FPAS_OP_RAISE:
            break;
        case FPAS_OP_JUMP:
            enqueue(&flow, id, step.a);
            break;
        case FPAS_OP_BRANCH:
            branch(&flow, point, step);
            break;
        case FPAS_OP_CALL:
            if (step.b >= count)
                fail(c, functions[id]->pos, FPAS_DIAG_INTERNAL ": Invalid call target");
            if (!routines[step.b].returns) {
                PUSH(c, routines[step.b].waiting, ((Point){id, point.at + 1}));
                break;
            }
            /* fall through */
        default:
            enqueue(&flow, id, point.at + 1);
            break;
        }
    }
    for (Id i = 0; i < count; ++i) {
        Function *fn = functions[i];
        if (fn->result != TY_VOID && fn->definition && fn->fallthrough < fn->code.count &&
            routines[i].seen[fn->fallthrough])
            fail(c, fn->pos, "Function may exit without returning a value");
    }
}
