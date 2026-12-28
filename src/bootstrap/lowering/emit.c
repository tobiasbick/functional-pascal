/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

Id reg(Generator *g, Id type, uint8_t role)
{
    Id result = g->fn->registers.count;
    PUSH(g->c, g->fn->registers, type);
    PUSH(g->c, g->fn->roles, role);
    return result;
}

Value slot(Generator *g, Id type)
{
    return (Value){type, reg(g, type, owned_type(g->c, type) ? FPAS_ROLE_OWNER : FPAS_ROLE_VALUE)};
}

uint32_t pc(const Generator *g)
{
    return g->fn->code.count;
}

const TypeBindings *generator_bindings(const Generator *g)
{
    return g->type_bindings ? g->type_bindings : &g->fn->bindings;
}

uint32_t instruction(Generator *g, uint16_t op, Id a, Id b, Id c, Id d)
{
    uint32_t at = pc(g);
    PUSH(g->c, g->fn->code, ((FpasInstruction){op, 0, a, b, c, d}));
    return at;
}

void patch(Generator *g, uint32_t at, unsigned argument, uint32_t target)
{
    FpasInstruction *op = &g->fn->code.data[at];
    switch (argument) {
    case 0: op->a = target; break;
    case 1: op->b = target; break;
    case 2: op->c = target; break;
    }
}

void patch_list(Generator *g, const Jumps *jumps, unsigned argument)
{
    for (Id i = 0; i < jumps->count; ++i)
        patch(g, jumps->data[i], argument, pc(g));
}

void jump_to(Generator *g, uint32_t target)
{
    EMIT(g, JUMP, target, 0, 0, 0);
}

void branch_to(Generator *g, Value condition, uint32_t yes, uint32_t no)
{
    EMIT(g, BRANCH, condition.reg, yes, no, 0);
}

Value load_constant(Generator *g, Id type, uint64_t bits)
{
    return load_bits(g, type, (FpasBits){.low = bits});
}

Value load_bits(Generator *g, Id type, FpasBits bits)
{
    Value result = slot(g, type);
    EMIT(g, LOAD_CONST, result.reg, constant(g->c, type, bits), 0, 0);
    return result;
}

Value copy_value(Generator *g, Value value)
{
    Value copy = slot(g, value.type);
    EMIT(g, COPY, copy.reg, value.reg, 0, 0);
    return copy;
}

void store_window(Generator *g, Id destination, Value value, Position pos)
{
    bool owned = owned_type(g->c, value.type);
    if (owned && !temporary_owner(g, value))
        fail(g->c, pos, "A scoped or borrowed resource cannot be moved");
    instruction(g, owned ? FPAS_OP_MOVE_OWNED : FPAS_OP_COPY, destination, value.reg, 0, 0);
}

bool temporary_owner(Generator *g, Value value)
{
    if (value.reg == NONE || g->fn->roles.data[value.reg] != FPAS_ROLE_OWNER)
        return false;
    for (Id i = 0; i < g->locals.count; ++i)
        if (g->locals.data[i].slot.reg == value.reg)
            return false;
    return true;
}

Value extract_field(Generator *g, Value parent, Id field, Id type, Position pos)
{
    Value result = slot(g, type);
    bool owned = owned_type(g->c, type);
    if (owned && !temporary_owner(g, parent))
        fail(g->c, pos, "Cannot move a field out of a scoped or borrowed resource");
    instruction(g, owned ? FPAS_OP_TAKE_FIELD : FPAS_OP_GET_FIELD, result.reg, parent.reg, field, 0);
    return result;
}

Value typed(Generator *g, Expr *expr, Value value, Id expected)
{
    if (expected != NONE && expected != value.type) {
        if (canonical_type(g->c, expected) == canonical_type(g->c, value.type)) {
            const Type *want = type_at(g->c, expected), *got = type_at(g->c, value.type);
            if (want && got && want->kind == TY_CALL && got->kind == TY_CALL && want->pure && !got->pure && expr->kind != EX_LAMBDA)
                fail(g->c, expr->pos, "Ordinary function cannot be used where a pure function is required");
            value.type = expected;
            return value;
        }
        if ((descriptor_kind(g, value.type) == TY_SUBRANGE && expected == TY_INT) ||
            (descriptor_kind(g, expected) == TY_SUBRANGE && value.type == TY_INT)) {
            Value converted = slot(g, expected);
            EMIT(g, CONVERT, converted.reg, value.reg, 0, 0);
            return converted;
        }
        fail(g->c, expr->pos, "Expression type mismatch (expected type %u, found %u)", expected, value.type);
    }
    return value;
}

void raise_literal(Generator *g, const char *message)
{
    Value text = load_constant(g, TY_STRING, name_id(g->c, message));
    EMIT(g, RAISE, text.reg, FPAS_PANIC, 0, 0);
}
