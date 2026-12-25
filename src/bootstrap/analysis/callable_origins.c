/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#analysis) */

#include "analysis/analysis.h"

enum { HAS_SOURCE = 1, UNRESOLVED = 2 };

typedef struct {
    Id head; /* One-based index of the first dependent edge. */
    uint8_t state;
} Origin;

typedef struct { Id dependent, next; } OriginLink;

typedef struct {
    Compiler *c;
    Id *bases;
    Origin *values;
    VECTOR(OriginLink) links;
} Origins;

static bool callable(Compiler *c, Id type)
{
    Type *layout = type_at(c, type);
    return layout && layout->kind == TY_CALL;
}

static Id register_origin(Origins *o, Id function, Id reg)
{
    const Function *fn = o->c->functions.data[function];
    if (reg == NONE)
        return NONE;
    if (reg >= fn->registers.count)
        fail(o->c, fn->pos, "Parallel effect analysis found an invalid register");
    return callable(o->c, fn->registers.data[reg]) ? o->bases[function] + reg : NONE;
}

static Id return_origin(Origins *o, Id function)
{
    return o->bases[function] + o->c->functions.data[function]->registers.count;
}

static void depends_on(Origins *o, Id dest, Id source)
{
    if (dest == NONE)
        return;
    o->values[dest].state |= HAS_SOURCE;
    if (source == NONE) {
        o->values[dest].state |= UNRESOLVED;
    } else {
        PUSH(o->c, o->links, ((OriginLink){dest, o->values[source].head}));
        o->values[source].head = o->links.count;
    }
}

static void link_graph(Origins *o, Id function, FpasInstruction op)
{
    const FpasGraph *graph = &o->c->graphs.data[op.a];
    for (Id i = 0; i < graph->node_count; ++i) {
        const FpasGraphNode *node = &graph->nodes[i];
        depends_on(o, register_origin(o, function, op.c + i), return_origin(o, node->function));
        for (Id j = 0; j < node->argument_count; ++j) {
            FpasGraphArgument arg = node->arguments[j];
            Id source = arg.kind == FPAS_GRAPH_CAPTURE ? register_origin(o, function, op.b + arg.index) :
                        return_origin(o, graph->nodes[arg.index].function);
            depends_on(o, register_origin(o, node->function, j), source);
        }
    }
}

static void link_closure(Origins *o, Id function, FpasInstruction op)
{
    Id dest = register_origin(o, function, op.a);
    if (dest == NONE)
        fail(o->c, o->c->functions.data[function]->pos, "A closure needs a callable destination");
    o->values[dest].state |= HAS_SOURCE;
    for (Id i = 0; i < op.d; ++i)
        depends_on(o, register_origin(o, op.b, i), register_origin(o, function, op.c + i));
}

static void link_function(Origins *o, Id id)
{
    Compiler *c = o->c;
    const Function *fn = c->functions.data[id];
    if (!fn->parallel_node) {
        Id captures = 0;
        for (Id i = 0; i < fn->captures.count; ++i)
            captures += !fn->captures.data[i].unavailable;
        for (Id i = 0; i < fn->parameters.count; ++i)
            depends_on(o, register_origin(o, id, captures + i), NONE);
    }
    for (Id i = 0; i < fn->code.count; ++i) {
        FpasInstruction op = fn->code.data[i];
        Id source = NONE;
        switch (op.opcode) {
        case FPAS_OP_RUN_GRAPH:
            link_graph(o, id, op);
            continue;
        case FPAS_OP_MAKE_CLOSURE:
            link_closure(o, id, op);
            continue;
        case FPAS_OP_RETURN:
            if (callable(c, fn->result))
                depends_on(o, return_origin(o, id), register_origin(o, id, op.a));
            continue;
        case FPAS_OP_COPY:
            source = register_origin(o, id, op.b);
            break;
        case FPAS_OP_CALL:
            source = return_origin(o, op.b);
            break;
        case FPAS_OP_GLOBAL_GET:
            if (!c->globals.data[op.b]->mutable)
                source = return_origin(o, c->globals.data[op.b]->initializer);
            break;
        case FPAS_OP_LOCAL_PLACE:
            /* A var argument can replace the original value through this place. */
            depends_on(o, register_origin(o, id, op.b), NONE);
            break;
        default:
            break;
        }
        depends_on(o, register_origin(o, id, fpas_register_access(op).write), source);
    }
}

static void propagate_unknown(Origins *o, Id count)
{
    Id *queue = allocate(o->c, count, sizeof(*queue));
    Id tail = 0;
    for (Id i = 0; i < count; ++i) {
        Origin *value = &o->values[i];
        if (!(value->state & HAS_SOURCE) || (value->state & UNRESOLVED)) {
            value->state |= UNRESOLVED;
            queue[tail++] = i;
        }
    }
    for (Id i = 0; i < tail; ++i) {
        for (Id edge = o->values[queue[i]].head; edge != 0; edge = o->links.data[edge - 1].next) {
            Id dest = o->links.data[edge - 1].dependent;
            if (!(o->values[dest].state & UNRESOLVED)) {
                o->values[dest].state |= UNRESOLVED;
                queue[tail++] = dest;
            }
        }
    }
}

bool *unresolved_callable_functions(Compiler *c)
{
    Origins origins = {.c = c, .bases = allocate(c, c->functions.count, sizeof(Id))};
    Id count = 0;
    for (Id i = 0; i < c->functions.count; ++i) {
        Id registers = c->functions.data[i]->registers.count;
        if (registers >= NONE - count)
            fail(c, (Position){0}, "Too many registers for parallel effect checking");
        origins.bases[i] = count;
        count += registers + 1;
    }
    origins.values = allocate(c, count, sizeof(*origins.values));
    for (Id i = 0; i < c->functions.count; ++i)
        link_function(&origins, i);
    propagate_unknown(&origins, count);

    bool *unresolved = allocate(c, c->functions.count, sizeof(*unresolved));
    for (Id i = 0; i < c->functions.count; ++i) {
        const Function *fn = c->functions.data[i];
        for (Id j = 0; j < fn->code.count; ++j) {
            FpasInstruction op = fn->code.data[j];
            if (op.opcode == FPAS_OP_CALL_VALUE &&
                (origins.values[origins.bases[i] + op.b].state & UNRESOLVED)) {
                unresolved[i] = true;
                break;
            }
        }
    }
    return unresolved;
}
