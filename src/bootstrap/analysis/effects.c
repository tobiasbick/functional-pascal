/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#analysis) */

#include "analysis/analysis.h"
#include "diagnostic_codes.h"

#include <string.h>

typedef VECTOR(Id) Indices;

typedef enum { CONTRACT, GENERATOR, INITIALIZER } EffectContext;

typedef struct {
    Compiler *c;
    Indices *closures;
    const FpasInstruction ***single_defs;
    bool *visited_functions, *visited_owners;
    Indices pending;
    Position pos;
    EffectContext context;
    Id initializing;
} Effects;

static void visit_function(Effects *e, Id id)
{
    if (!e->visited_functions[id]) {
        e->visited_functions[id] = true;
        PUSH(e->c, e->pending, id);
    }
}

static void visit_owner(Effects *e, Id type)
{
    if (!owned_type(e->c, type))
        return;
    Id index = type - FPAS_FIRST_DESCRIPTOR;
    if (e->visited_owners[index])
        return;
    e->visited_owners[index] = true;
    Type *layout = type_at(e->c, type);
    if (layout->release)
        visit_function(e, layout->release - 1);
    switch (layout->kind) {
    case TY_ARRAY: case TY_OPTION:
        visit_owner(e, layout->first);
        break;
    case TY_DICT: case TY_RESULT:
        visit_owner(e, layout->first);
        visit_owner(e, layout->second);
        break;
    case TY_RECORD:
        for (Id i = 0; i < layout->fields.count; ++i)
            visit_owner(e, layout->fields.data[i].type);
        break;
    case TY_ENUM:
        for (Id i = 0; i < layout->variants.count; ++i) {
            const Variant *variant = &layout->variants.data[i];
            for (Id j = 0; j < variant->fields.count; ++j)
                visit_owner(e, variant->fields.data[j].type);
        }
        break;
    }
}

/* Sentinel stored in single_defs when a register has multiple defs or its address is taken. */
static const FpasInstruction multi_def_sentinel = {0};

static const FpasInstruction **function_defs(Effects *e, const Function *fn)
{
    if (!e->single_defs[fn->index]) {
        const FpasInstruction **defs = allocate(e->c, fn->registers.count ? fn->registers.count : 1,
                                                sizeof(*defs));
        for (Id i = 0; i < fn->code.count; ++i) {
            const FpasInstruction *op = &fn->code.data[i];
            if (op->opcode == FPAS_OP_LOCAL_PLACE && op->b < fn->registers.count) {
                defs[op->b] = &multi_def_sentinel;
            }
            Id write = fpas_register_access(*op).write;
            if (write != NONE && write < fn->registers.count)
                defs[write] = defs[write] ? &multi_def_sentinel : op;
        }
        e->single_defs[fn->index] = defs;
    }
    return e->single_defs[fn->index];
}

/* Follow a value through copies with a unique, immutable definition. */
static Id closure_target(Effects *e, const Function *fn, Id reg)
{
    Compiler *c = e->c;
    size_t remaining = fn->registers.count;
    size_t globals = c->globals.count;
    while (remaining--) {
        if (reg >= fn->registers.count)
            return NONE;
        const FpasInstruction *definition = function_defs(e, fn)[reg];
        if (!definition || definition == &multi_def_sentinel)
            return NONE;
        if (definition->opcode == FPAS_OP_MAKE_CLOSURE)
            return definition->b;
        if (definition->opcode == FPAS_OP_GLOBAL_GET && !c->globals.data[definition->b]->mutable) {
            if (globals-- == 0)
                return NONE;
            fn = c->functions.data[c->globals.data[definition->b]->initializer];
            remaining = fn->registers.count;
            if (!fn->code.count || fn->code.data[fn->code.count - 1].opcode != FPAS_OP_RETURN)
                return NONE;
            reg = fn->code.data[fn->code.count - 1].a;
        } else if (definition->opcode == FPAS_OP_COPY) {
            reg = definition->b;
        } else {
            return NONE;
        }
    }
    return NONE;
}

static void visit_global(Effects *e, Id id)
{
    const Global *target = e->c->globals.data[id];
    if (e->context == GENERATOR && target->mutable)
        fail(e->c, e->pos, "array.GenerateParallel Item cannot access a mutable global");
    if (e->context == INITIALIZER && id >= e->initializing) {
        const Global *current = e->c->globals.data[e->initializing];
        fail(e->c, e->pos, FPAS_DIAG_GLOBAL_INITIALIZATION
             ": Global initializer %s depends on an uninitialized global %s",
             spelling(e->c, current->name), spelling(e->c, target->name));
    }
}

static void visit_indirect(Effects *e, const Function *fn, FpasInstruction op)
{
    if (e->context != CONTRACT || op.opcode == FPAS_OP_GENERATE_PARALLEL) {
        Id target = closure_target(e, fn, op.b);
        if (target != NONE) {
            visit_function(e, target);
            return;
        }
        if (e->context == GENERATOR || op.opcode == FPAS_OP_GENERATE_PARALLEL)
            fail(e->c, e->pos, "array.GenerateParallel Item has an unresolved indirect call");
    }
    Id signature = canonical_type(e->c, fn->registers.data[op.b]);
    Indices targets = e->closures[signature - FPAS_FIRST_DESCRIPTOR];
    if (!targets.count && e->context == INITIALIZER)
        fail(e->c, e->pos, FPAS_DIAG_GLOBAL_INITIALIZATION
             ": Global initializer %s has an unprovable dependency through an indirect call",
             spelling(e->c, e->c->globals.data[e->initializing]->name));
    for (Id j = 0; j < targets.count; ++j)
        visit_function(e, targets.data[j]);
}

static void visit_code(Effects *e, ContractUse use)
{
    const Function *fn = use.fn;
    for (Id i = use.first_register; i < use.last_register; ++i)
        if (fn->roles.data[i] == FPAS_ROLE_OWNER)
            visit_owner(e, fn->registers.data[i]);
    for (Id i = use.first_code; i < use.last_code; ++i) {
        FpasInstruction op = fn->code.data[i];
        switch (op.opcode) {
        case FPAS_OP_CALL:
            visit_function(e, op.b);
            break;
        case FPAS_OP_GENERATE_PARALLEL:
        case FPAS_OP_CALL_VALUE:
            visit_indirect(e, fn, op);
            break;
        case FPAS_OP_RUN_GRAPH: {
            FpasGraph graph = e->c->graphs.data[op.a];
            for (Id j = 0; j < graph.node_count; ++j)
                visit_function(e, graph.nodes[j].function);
            break;
        }
        case FPAS_OP_GLOBAL_GET: case FPAS_OP_GLOBAL_PLACE:
            visit_global(e, op.b);
            break;
        case FPAS_OP_GLOBAL_SET:
            if (e->context == CONTRACT)
                fail(e->c, e->pos, "A contract clause cannot write to a mutable global");
            visit_global(e, op.a);
            break;
        case FPAS_OP_ATOMIC:
            if (e->context == GENERATOR)
                fail(e->c, e->pos, "array.GenerateParallel Item cannot call raw runtime operations");
            if (e->context == CONTRACT)
                fail(e->c, e->pos, "Host I/O is not allowed in a contract clause");
            break;
        case FPAS_OP_CALL_C:
            if (e->context == GENERATOR && worker_math_import(e->c, e->c->c_imports.data[op.b]))
                break;
            /* fall through */
        case FPAS_OP_HOST_CALL:
        case FPAS_OP_SET_EXIT_CODE: case FPAS_OP_ARGUMENTS: case FPAS_OP_PLATFORM:
        case FPAS_OP_EXECUTABLE_PATH:
            if (e->context != INITIALIZER)
                fail(e->c, e->pos, e->context == GENERATOR ?
                     "array.GenerateParallel Item cannot perform host I/O or native C calls" :
                     "Host I/O is not allowed in a contract clause");
            break;
        default:
            break;
        }
    }
}

static void check_use(Effects *e, ContractUse use)
{
    e->pos = use.pos;
    e->pending.count = 0;
    visit_code(e, use);
    for (Id j = 0; j < e->pending.count; ++j) {
        Function *fn = e->c->functions.data[e->pending.data[j]];
        if (e->context == GENERATOR && fn->runtime_flags)
            fail(e->c, e->pos, "array.GenerateParallel Item cannot call raw runtime operations");
        visit_code(e, (ContractUse){.fn = fn, .last_code = fn->code.count, .last_register = fn->registers.count});
    }
}

static void begin_context(Effects *e, EffectContext context)
{
    e->context = context;
    memset(e->visited_functions, 0, e->c->functions.count * sizeof(bool));
    memset(e->visited_owners, 0, e->c->types.count * sizeof(bool));
}

void check_effects(Compiler *c)
{
    if (!c->contracts.count && !c->generators.count && !c->globals.count)
        return;
    Effects e = {.c = c, .closures = allocate(c, c->types.count, sizeof(Indices)),
        .single_defs = allocate(c, c->functions.count, sizeof(*e.single_defs)),
        .visited_functions = allocate(c, c->functions.count, sizeof(bool)),
        .visited_owners = allocate(c, c->types.count, sizeof(bool))};
    bool *known_closure = allocate(c, c->functions.count, sizeof(bool));
    for (Id i = 0; i < c->functions.count; ++i) {
        const Function *fn = c->functions.data[i];
        for (Id j = 0; j < fn->code.count; ++j) {
            FpasInstruction op = fn->code.data[j];
            if (op.opcode == FPAS_OP_MAKE_CLOSURE && !known_closure[op.b]) {
                known_closure[op.b] = true;
                Id type = canonical_type(c, c->functions.data[op.b]->type) - FPAS_FIRST_DESCRIPTOR;
                PUSH(c, e.closures[type], op.b);
            }
        }
    }
    begin_context(&e, CONTRACT);
    for (Id i = 0; i < c->contracts.count; ++i)
        check_use(&e, c->contracts.data[i]);
    begin_context(&e, GENERATOR);
    for (Id i = 0; i < c->generators.count; ++i)
        check_use(&e, c->generators.data[i]);

    /* Global IDs follow initialization order. A routine safe at an earlier
       initializer stays safe as more globals become available. */
    begin_context(&e, INITIALIZER);
    for (Id i = 0; i < c->globals.count; ++i) {
        const Global *global = c->globals.data[i];
        Function *fn = c->functions.data[global->initializer];
        e.initializing = i;
        check_use(&e, (ContractUse){.fn = fn, .pos = {global->unit, global->name_offset},
                                   .last_code = fn->code.count, .last_register = fn->registers.count});
    }
}
