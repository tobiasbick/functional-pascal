/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

Value propagate(Generator *g, Expr *expr)
{
    if (g->fn->parallel_node)
        fail(g->c, expr->pos, "try is not allowed directly in a parallel initializer");
    Type *result = type_at(g->c, g->fn->result);
    if (g->contract || !result || (result->kind != TY_OPTION && result->kind != TY_RESULT))
        fail(g->c, expr->pos, "try requires an option or result routine and cannot appear in a contract");
    Value value = evaluate(g, expr->left, NONE);
    Type *operand = type_at(g->c, value.type);
    if (!operand || operand->kind != result->kind ||
        (result->kind == TY_RESULT && operand->second != result->second))
        fail(g->c, expr->pos, "try operand must match the routine's option or result error type");
    bool option = operand->kind == TY_OPTION;
    Value tag = slot(g, TY_INT);
    EMIT(g, GET_TAG, tag.reg, value.reg, 0, 0);
    Value success = load_constant(g, TY_INT, option ? 1 : 0);
    Value condition = slot(g, TY_BOOL);
    EMIT(g, COMPARE, condition.reg, tag.reg, success.reg, 0);
    Id branch = pc(g);
    branch_to(g, condition, NONE, branch + 1);

    if (value.type == g->fn->result) {
        if (owned_type(g->c, value.type) && !temporary_owner(g, value))
            fail(g->c, expr->pos, "Cannot return a scoped or borrowed resource");
        return_value(g, value);
    } else {
        Value failure = {0};
        if (!option)
            failure = extract_field(g, value, 0, operand->second, expr->pos);
        if (temporary_owner(g, value))
            EMIT(g, DROP_OWNER, value.reg, 0, 0, 0);
        Value returned = slot(g, g->fn->result);
        EMIT(g, MAKE_VARIANT, returned.reg, option ? 0 : 1, failure.reg, option ? 0 : 1);
        return_value(g, returned);
    }
    patch(g, branch, 1, pc(g));
    Value payload = extract_field(g, value, 0, operand->first, expr->pos);
    if (temporary_owner(g, value))
        EMIT(g, DROP_OWNER, value.reg, 0, 0, 0);
    return payload;
}
