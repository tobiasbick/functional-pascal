/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "lowering/patterns/pattern.h"

#include "text/utf8.h"

static uint16_t integer_operator(unsigned op)
{
    switch (op) {
    case '+': return FPAS_OP_ADD;
    case '-': return FPAS_OP_SUB;
    case '*': return FPAS_OP_MUL;
    case BIN_DIV: return FPAS_OP_IDIV;
    case BIN_MOD: return FPAS_OP_MOD;
    case BIN_SHL: return FPAS_OP_SHL;
    case BIN_SHR: return FPAS_OP_SHR;
    case BIN_AND: return FPAS_OP_BIT_AND;
    case BIN_OR: return FPAS_OP_BIT_OR;
    case BIN_XOR: return FPAS_OP_BIT_XOR;
    default: return 0;
    }
}

static bool fold(Generator *g, Expr *expr, Id type, FpasBits *bits, unsigned depth);

static bool named(Generator *g, Expr *expr, Id type, FpasBits *bits, unsigned depth)
{
    Reference ref = reference(g, expr);
    if (ref.kind == REF_LOCAL) {
        const FpasConstant *value = g->locals.data[ref.id].constant;
        if (!value || value->type != type)
            return false;
        *bits = value->value;
        return true;
    }
    if (ref.kind == REF_GLOBAL) {
        Global *global = g->c->globals.data[ref.id];
        if (global->mutable || resolve_type(g->c, global->type, NULL, global->expression->pos) != type)
            return false;
        Generator scope = {.c = g->c, .unit = global->unit, .fn = g->fn};
        return fold(&scope, global->expression, type, bits, depth + 1);
    }
    Type *layout = type_at(g->c, type);
    if (layout && layout->kind == TY_ENUM) {
        Field field, *fields = &field;
        Id found, tag, count;
        if (variant_info(g, ref, type, &found, &tag, &fields, &count) && found == type && count == 0) {
            *bits = (FpasBits){.low = pattern_ordinal_enum(layout) ?
                                     (uint64_t)layout->variants.data[tag].ordinal : tag};
            return true;
        }
    }
    return false;
}

static bool fold_integer(Generator *g, Expr *expr, Id type, Id storage, FpasBits *bits, unsigned depth)
{
    const FpasIntegerType *format = integer_storage(storage);
    if (!format)
        return false;
    if (expr->kind == EX_INT)
        return numeric_literal_bits(g->c, expr, storage, false, bits);
    if (expr->kind == EX_UNARY) {
        if (expr->op == '-' && expr->left->kind == EX_INT)
            return numeric_literal_bits(g->c, expr->left, storage, true, bits);
        FpasBits value;
        if (!fold(g, expr->left, type, &value, depth + 1))
            return false;
        FpasBits zero = {0};
        return (expr->op == UN_NOT ? fpas_integer_bits(FPAS_OP_BIT_NOT, format, value, zero, bits) :
                fpas_integer_operation(FPAS_OP_NEG, format, value, zero, bits)) == FPAS_INTEGER_OK;
    }
    FpasBits left, right;
    uint16_t op = expr->kind == EX_BINARY ? integer_operator(expr->op) : 0;
    if (!op || !fold(g, expr->left, type, &left, depth + 1) ||
        !fold(g, expr->right, type, &right, depth + 1))
        return false;
    if (op >= FPAS_OP_BIT_AND)
        return fpas_integer_bits(op, format, left, right, bits) == FPAS_INTEGER_OK;
    return fpas_integer_operation(op, format, left, right, bits) == FPAS_INTEGER_OK;
}

static bool fold(Generator *g, Expr *expr, Id type, FpasBits *bits, unsigned depth)
{
    if (depth > 128)
        return false;
    Type *layout = type_at(g->c, type);
    if (expr->kind == EX_NAME || expr->kind == EX_FIELD)
        return named(g, expr, type, bits, depth);
    if (expr->kind == EX_CAST) {
        Id target = resolve_type(g->c, expr->name, generator_bindings(g), expr->pos);
        if (target != type)
            return false;
        layout = type_at(g->c, type);
        if (layout && layout->kind == TY_DISTINCT)
            return fold(g, expr->left, layout->first, bits, depth + 1);
        return integer_storage(storage_type(g->c, type)) && fold(g, expr->left, type, bits, depth + 1);
    }
    if (layout && layout->kind == TY_DISTINCT && expr->kind == EX_CALL && expr->arguments.count == 1) {
        Argument arg = expr->arguments.data[0];
        Reference ref = reference(g, expr->left);
        if (ref.kind == REF_TYPE && ref.id == type && !arg.borrow && arg.name == NONE)
            return fold(g, arg.value, type_at(g->c, type)->first, bits, depth + 1);
    }
    if (layout && layout->kind == TY_DISTINCT)
        return false;
    Id storage = storage_type(g->c, type);
    if (storage == TY_CHAR) {
        if (expr->kind != EX_TEXT)
            return false;
        const FpasString text = g->c->strings.data[expr->name];
        uint32_t scalar;
        const size_t width = fpas_decode_scalar((const uint8_t *)text.bytes, text.length, &scalar);
        if (width == 0 || width != text.length)
            return false;
        *bits = (FpasBits){.low = scalar};
        return true;
    }
    if (expr->kind == EX_TEXT && storage == TY_STRING) {
        *bits = (FpasBits){.low = expr->name};
        return true;
    }
    if (expr->kind == EX_BOOL && storage == TY_BOOL) {
        *bits = (FpasBits){.low = expr->integer};
        return true;
    }
    return fold_integer(g, expr, type, storage, bits, depth);
}

bool scalar_constant(Generator *g, Expr *expr, Id type, FpasBits *bits)
{
    if (!fold(g, expr, type, bits, 0))
        return false;
    Type *layout = type_at(g->c, type);
    if (layout && layout->kind == TY_SUBRANGE) {
        int64_t value = fpas_signed_int64(bits->low);
        return value >= layout->low && value <= layout->high;
    }
    return true;
}

bool integer_constant(Generator *g, Expr *expr, Id type, FpasBits *bits)
{
    if (scalar_constant(g, expr, type, bits))
        return true;
    if (type != TY_INT)
        return false;
    Id actual = hint(g, expr, NONE);
    return descriptor_kind(g, actual) == TY_SUBRANGE && scalar_constant(g, expr, actual, bits);
}

void remember_pattern_constant(Generator *g, Expr *expression)
{
    /* Resolve the initializer in the scope where it was evaluated. */
    Id index = --g->locals.count;
    Id type = g->locals.data[index].slot.type;
    FpasBits bits = {0};
    bool known = pattern_subject(g->c, type) && scalar_constant(g, expression, type, &bits);
    ++g->locals.count;
    if (known) {
        FpasConstant *value = allocate(g->c, 1, sizeof(*value));
        *value = (FpasConstant){.type = type, .value = bits};
        g->locals.data[index].constant = value;
    }
}
