/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"
#include "numeric/integer.h"

typedef struct {
    Value value;
    unsigned ordinal;
    bool known;
} BitBound;

Id bit_storage(Compiler *c, Id type)
{
    Id storage = storage_type(c, type);
    return storage >= FPAS_TYPE_INT8 && storage <= FPAS_TYPE_UINT128 ? storage : NONE;
}

Id bit_selection_type(Compiler *c, Id base, bool range)
{
    Type *type = type_at(c, base);
    return !range ? TY_BOOL : type && type->kind == TY_SUBRANGE ? TY_INT : base;
}

static Value convert(Generator *g, Value value, Id type)
{
    if (value.type == type)
        return value;
    Value result = slot(g, type);
    EMIT(g, CONVERT, result.reg, value.reg, 0, 0);
    return result;
}

static Value binary(Generator *g, uint16_t op, Value left, Value right)
{
    Value result = slot(g, left.type);
    instruction(g, op, result.reg, left.reg, right.reg, 0);
    return result;
}

static Value invert(Generator *g, Value value)
{
    Value result = slot(g, value.type);
    EMIT(g, BIT_NOT, result.reg, value.reg, 0, 0);
    return result;
}

static Value compare(Generator *g, Value left, Value right, Id predicate)
{
    Value result = slot(g, TY_BOOL);
    EMIT(g, COMPARE, result.reg, left.reg, right.reg, predicate);
    return result;
}

static void require_shift_count(Generator *g, Value count)
{
    /* Checked shifts report FP5101 through the native numeric failure path. */
    Value zero = load_constant(g, count.type, 0);
    (void)binary(g, FPAS_OP_SHR, zero, count);
}

static void trap_if(Generator *g, Value condition, Id storage, unsigned width)
{
    Id branch = pc(g);
    branch_to(g, condition, branch + 1, NONE);
    require_shift_count(g, load_constant(g, storage, width));
    patch(g, branch, 2, pc(g));
}

static BitBound compile_bound(Generator *g, Expr *source, Id storage, unsigned width)
{
    FpasBits constant;
    bool known = integer_constant(g, source, storage, &constant);
    bool literal = source->kind == EX_INT ||
                   (source->kind == EX_UNARY && source->op == '-' && source->left->kind == EX_INT);
    if ((known && (constant.high != 0 || constant.low >= width)) || (literal && !known))
        fail(g->c, source->pos, "Bit index is outside the integer width");
    BitBound bound = {.value = evaluate(g, source, storage), .known = known};
    if (known)
        bound.ordinal = (unsigned)constant.low;
    return bound;
}

BitSelection compile_bit_selection(Generator *g, Expr *expr, Id base)
{
    Id storage = bit_storage(g->c, base);
    unsigned width = fpas_integer_type((uint8_t)storage)->width;
    bool range = expr->third != NULL;
    BitBound low = compile_bound(g, expr->right, storage, width);
    BitSelection selection = {.low = low.value, .result = bit_selection_type(g->c, base, range),
                              .width = width};
    if (!range) {
        if (!low.known)
            require_shift_count(g, low.value);
        selection.mask = load_constant(g, storage, 1);
        return selection;
    }

    BitBound high = compile_bound(g, expr->third, storage, width);
    Value unused;
    if (low.known && high.known) {
        if (high.ordinal < low.ordinal)
            fail(g->c, expr->pos, "Bit range is empty");
        selection.constant_width = high.ordinal - low.ordinal + 1;
        unused = load_constant(g, storage, width - selection.constant_width);
    } else {
        if (!low.known)
            require_shift_count(g, low.value);
        if (!high.known)
            require_shift_count(g, high.value);
        trap_if(g, compare(g, low.value, high.value, 4), storage, width);
        Value difference = binary(g, FPAS_OP_SUB, high.value, low.value);
        Value last = load_constant(g, storage, width - 1);
        unused = binary(g, FPAS_OP_SUB, last, difference);
    }
    /* Shifting down all ones also yields a full mask when unused is zero. */
    Value ones = invert(g, load_constant(g, storage, 0));
    selection.mask = binary(g, FPAS_OP_SHR, ones, unused);
    return selection;
}

Value read_bits(Generator *g, Value base, const BitSelection *selection)
{
    Id storage = selection->low.type;
    Value word = convert(g, base, storage);
    Value shifted = binary(g, FPAS_OP_SHR, word, selection->low);
    Value selected = binary(g, FPAS_OP_BIT_AND, shifted, selection->mask);
    if (selection->result == TY_BOOL)
        return compare(g, selected, selection->mask, 0);
    return convert(g, selected, selection->result);
}

static Value bit_value(Generator *g, Value flag, const BitSelection *selection)
{
    Value value = slot(g, selection->low.type);
    Id branch = pc(g);
    branch_to(g, flag, branch + 1, NONE);
    EMIT(g, COPY, value.reg, selection->mask.reg, 0, 0);
    Id done = pc(g);
    jump_to(g, NONE);
    patch(g, branch, 2, pc(g));
    Value zero = load_constant(g, value.type, 0);
    EMIT(g, COPY, value.reg, zero.reg, 0, 0);
    patch(g, done, 0, pc(g));
    return value;
}

static void check_fit(Generator *g, const BitSelection *selection, Value value, Expr *source)
{
    unsigned width = selection->constant_width;
    if (width == selection->width)
        return;
    FpasBits constant;
    Id storage = selection->low.type;
    if (source && width && integer_constant(g, source, selection->result, &constant)) {
        const FpasIntegerType *format = fpas_integer_type((uint8_t)storage);
        FpasBits outside;
        if (fpas_integer_bits(FPAS_OP_SHR, format, constant, (FpasBits){.low = width},
                              &outside) != FPAS_INTEGER_OK || outside.low != 0 || outside.high != 0)
            fail(g->c, source->pos, "Value does not fit the selected bits");
        return;
    }
    Value outside = binary(g, FPAS_OP_BIT_AND, value, invert(g, selection->mask));
    Value zero = load_constant(g, storage, 0);
    trap_if(g, compare(g, outside, zero, 1), storage, selection->width);
}

Value replace_bits(Generator *g, Value base, const BitSelection *selection, Value value, Expr *source)
{
    Id storage = selection->low.type;
    Value incoming;
    if (selection->result == TY_BOOL) {
        incoming = bit_value(g, value, selection);
    } else {
        incoming = convert(g, value, storage);
        check_fit(g, selection, incoming, source);
    }
    Value positioned = binary(g, FPAS_OP_SHL, incoming, selection->low);
    Value field = binary(g, FPAS_OP_SHL, selection->mask, selection->low);
    Value word = convert(g, base, storage);
    Value cleared = binary(g, FPAS_OP_BIT_AND, word, invert(g, field));
    return convert(g, binary(g, FPAS_OP_BIT_OR, cleared, positioned), base.type);
}
