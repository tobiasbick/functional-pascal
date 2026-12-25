/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#parallel-blocks) */

#include "emit.h"

typedef struct {
    Id type, binding;
    Position pos;
} ParallelBinding;

typedef struct {
    Id *indices;
    VECTOR(FpasTypeId) types;
    VECTOR(Id) locals;
} GraphCaptures;

static ParallelBinding *declare_bindings(Generator *g, Block *block)
{
    Id count = block->statements.count;
    ParallelBinding *bindings = allocate(g->c, count, sizeof(*bindings));
    Id outer = g->locals.count;
    for (Id i = 0; i < count; ++i) {
        Statement *item = &block->statements.data[i];
        check_binding_name(g, item->name, item->pos);
        Id type = resolve_type(g->c, item->type, generator_bindings(g), item->pos);
        if (owned_type(g->c, type))
            fail(g->c, item->pos, "Parallel bindings cannot hold resource values");
        add_local(g, item->name, (Value){type, NONE}, false, false);
        bindings[i] = (ParallelBinding){type, g->locals.data[outer + i].binding, item->pos};
    }
    g->locals.count = outer;
    return bindings;
}

static Id capture(Generator *g, GraphCaptures *captures, Id local)
{
    if (captures->indices[local] == NONE) {
        captures->indices[local] = captures->types.count;
        PUSH(g->c, captures->types, g->locals.data[local].slot.type);
        PUSH(g->c, captures->locals, local);
    }
    return captures->indices[local];
}

static FpasGraphNode compile_node(Generator *outer, Block *block, const ParallelBinding *bindings,
                                 Id index, GraphCaptures *captures)
{
    Compiler *c = outer->c;
    const Statement *entry = &block->statements.data[index];
    Function *fn = allocate(c, 1, sizeof(*fn));
    *fn = (Function){.unit = outer->unit, .name = entry->name, .pos = entry->pos,
        .result = bindings[index].type, .parent = outer->fn, .checking = outer->fn->checking,
        .parallel_node = true, .specialization_depth = outer->fn->specialization_depth};
    Generator node = {.c = c, .unit = outer->unit, .fn = fn, .type_bindings = generator_bindings(outer)};
    for (Id i = 0; i < outer->locals.count; ++i) {
        Local local = outer->locals.data[i];
        local.unavailable |= local.mutable || local.borrow || owned_type(c, local.slot.type);
        local.used = false;
        local.slot.reg = local.unavailable ? NONE : reg(&node, local.slot.type, FPAS_ROLE_VALUE);
        PUSH(c, node.locals, local);
    }
    for (Id i = 0; i < block->statements.count; ++i) {
        Id type = bindings[i].type;
        Local local = {.name = block->statements.data[i].name, .binding = bindings[i].binding,
                       .slot = {type, reg(&node, type, FPAS_ROLE_VALUE)}, .graph_input = true};
        PUSH(c, node.locals, local);
    }
    Id candidates = node.locals.count;
    Id registers = fn->registers.count;
    Value value = evaluate(&node, entry->first, fn->result);
    EMIT(&node, RETURN, value.reg, 0, 0, 0);
    compact_inputs(&node, candidates, registers);

    VECTOR(FpasGraphArgument) arguments = {0};
    for (Id i = 0; i < candidates; ++i) {
        Local local = node.locals.data[i];
        if (!local.used)
            continue;
        PUSH(c, fn->parameters, ((Field){.type = local.slot.type}));
        FpasGraphArgument argument = i < outer->locals.count ?
            (FpasGraphArgument){FPAS_GRAPH_CAPTURE, capture(outer, captures, i)} :
            (FpasGraphArgument){FPAS_GRAPH_NODE_RESULT, i - outer->locals.count};
        PUSH(c, arguments, argument);
    }
    fn->index = function_add(c, fn);
    return (FpasGraphNode){entry->name, fn->index, arguments.count, arguments.data};
}

typedef struct { Id parent, next; bool visited, active; } Visit;

static void check_cycles(Compiler *c, const FpasGraphNode *nodes, const ParallelBinding *bindings, Id count)
{
    Visit *visits = allocate(c, count, sizeof(*visits));
    for (Id root = 0; root < count; ++root) {
        if (visits[root].visited)
            continue;
        visits[root] = (Visit){.parent = NONE, .visited = true, .active = true};
        Id current = root;
        while (current != NONE) {
            Visit *visit = &visits[current];
            if (visit->next == nodes[current].argument_count) {
                visit->active = false;
                current = visit->parent;
                continue;
            }
            FpasGraphArgument edge = nodes[current].arguments[visit->next++];
            if (edge.kind != FPAS_GRAPH_NODE_RESULT)
                continue;
            if (visits[edge.index].active)
                fail(c, bindings[current].pos, "Parallel dependency cycle: %s depends on %s",
                     spelling(c, nodes[current].name), spelling(c, nodes[edge.index].name));
            if (!visits[edge.index].visited) {
                visits[edge.index] = (Visit){.parent = current, .visited = true, .active = true};
                current = edge.index;
            }
        }
    }
}

void compile_parallel(Generator *g, Block *block, uint32_t cpu_percent)
{
    Compiler *c = g->c;
    Id count = block->statements.count;
    ParallelBinding *bindings = declare_bindings(g, block);
    FpasGraphNode *nodes = allocate(c, count, sizeof(*nodes));
    GraphCaptures captures = {.indices = allocate(c, g->locals.count, sizeof(Id))};
    for (Id i = 0; i < g->locals.count; ++i)
        captures.indices[i] = NONE;
    for (Id i = 0; i < count; ++i)
        nodes[i] = compile_node(g, block, bindings, i, &captures);
    check_cycles(c, nodes, bindings, count);

    Id base = captures.types.count ? g->fn->registers.count : 0;
    for (Id i = 0; i < captures.types.count; ++i)
        reg(g, captures.types.data[i], FPAS_ROLE_VALUE);
    for (Id i = 0; i < captures.types.count; ++i) {
        Value value = read_binding(g, (Reference){REF_LOCAL, captures.locals.data[i], 0}, bindings[0].pos);
        EMIT(g, COPY, base + i, value.reg, 0, 0);
    }

    Id output = g->fn->registers.count;
    for (Id i = 0; i < count; ++i) {
        add_local(g, nodes[i].name, slot(g, bindings[i].type), false, false);
        g->locals.data[g->locals.count - 1].binding = bindings[i].binding;
    }
    Id graph = g->fn->checking ? NONE : c->graphs.count;
    if (graph != NONE)
        PUSH(c, c->graphs, ((FpasGraph){captures.types.count, captures.types.data, count, nodes}));
    EMIT(g, RUN_GRAPH, graph, base, output, cpu_percent);
}
