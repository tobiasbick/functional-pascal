/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"
#include "numeric/number.h"

#include <string.h>

bool is_numeric(Id type)
{
    return fpas_is_number(type);
}

bool numeric_literal_bits(Compiler *c, Expr *expr, Id storage, bool negative, FpasBits *bits)
{
    FpasString digits = c->strings.data[expr->name];
    const char *text = digits.bytes;
    if (negative) {
        char *signed_text = allocate(c, digits.length + 2, 1);
        signed_text[0] = '-';
        memcpy(signed_text + 1, digits.bytes, digits.length);
        text = signed_text;
    }
    return fpas_number_parse((uint8_t)storage, text, bits) == FPAS_NUMBER_OK;
}

Value numeric_literal(Generator *g, Expr *expr, Id expected, bool negative)
{
    Id type = expected == NONE ? (expr->kind == EX_REAL ? FPAS_TYPE_FLOAT64 : TY_INT) : expected;
    Id storage = storage_type(g->c, type);
    if (!is_numeric(storage))
        fail(g->c, expr->pos, "Numeric literal needs a concrete numeric type");
    FpasBits bits;
    if (!numeric_literal_bits(g->c, expr, storage, negative, &bits))
        fail(g->c, expr->pos, "Numeric literal is out of range for %s", fpas_type_name(storage));
    Type *layout = type_at(g->c, type);
    if (layout && layout->kind == TY_SUBRANGE) {
        int64_t value = fpas_signed_int64(bits.low);
        if (value < layout->low || value > layout->high)
            fail(g->c, expr->pos, "Integer literal is outside the subrange");
    }
    return load_bits(g, type, bits);
}

Value evaluate_cast(Generator *g, Expr *expr, Id target)
{
    Type *layout = type_at(g->c, target);
    Id underlying = layout && layout->kind == TY_DISTINCT ? layout->first : NONE;
    Expr *operand = expr->left;
    bool negative = operand->kind == EX_UNARY && operand->op == '-';
    Expr *literal = negative ? operand->left : operand;
    bool target_numeric = is_numeric(storage_type(g->c, target));
    if (target_numeric && (literal->kind == EX_INT || literal->kind == EX_REAL))
        return numeric_literal(g, literal, target, negative);

    Value value = evaluate(g, operand, underlying);
    if (value.type == TY_CHAR && target == TY_CHAR)
        return value;
    if (value.type == TY_CHAR && target == TY_STRING) {
        Value text = slot(g, TY_STRING);
        EMIT(g, STRING_CHR, text.reg, value.reg, 0, 0);
        return text;
    }
    if ((value.type == TY_CHAR && target == TY_INT) || (value.type == TY_INT && target == TY_CHAR)) {
        Value result = slot(g, target);
        EMIT(g, CONVERT, result.reg, value.reg, 0, 0);
        return result;
    }
    if (value.type == TY_CHAR || target == TY_CHAR)
        fail(g->c, expr->pos, "Use int64 for the code point of a char");
    Type *source = type_at(g->c, value.type);
    if (underlying != NONE) {
        if (value.type != underlying)
            fail(g->c, expr->pos, "Distinct conversion requires the declared underlying type");
    } else if (source && source->kind == TY_DISTINCT) {
        if (target != source->first)
            fail(g->c, expr->pos, "Distinct conversion requires the declared underlying type");
    } else if (!satisfies_constraint(g->c, storage_type(g->c, target), CONSTRAINT_NUMERIC) ||
               !satisfies_constraint(g->c, storage_type(g->c, value.type), CONSTRAINT_NUMERIC)) {
        fail(g->c, expr->pos, "Numeric conversion needs a numeric operand");
    }
    if (value.type == target)
        return value;
    Value result = slot(g, target);
    EMIT(g, CONVERT, result.reg, value.reg, 0, 0);
    return result;
}
