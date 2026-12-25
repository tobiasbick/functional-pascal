/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#pattern-matching) */

#include "lowering/patterns/pattern.h"

static void test(Generator *g, Value subject, Value value, Id predicate, Jumps *misses)
{
    Value cond = slot(g, TY_BOOL);
    EMIT(g, COMPARE, cond.reg, subject.reg, value.reg, predicate);
    Id at = pc(g);
    branch_to(g, cond, at + 1, NONE);
    PUSH(g->c, *misses, at);
}

void emit_pattern(Generator *g, const Pattern *pattern, Value subject, Jumps *misses,
                  const PatternBindings *bindings)
{
    switch (pattern->kind) {
    case MATCH_ANY:
        break;
    case MATCH_BIND: {
        const PatternBinding *target = pattern_binding(bindings, pattern->as.name);
        if (target->reg != subject.reg)
            EMIT(g, COPY, target->reg, subject.reg, 0, 0);
        break;
    }
    case MATCH_RANGE: {
        if (pattern_ordinal_enum(type_at(g->c, subject.type))) {
            Value ordinal = slot(g, TY_INT);
            EMIT(g, ENUM_ORDINAL, ordinal.reg, subject.reg, 0, 0);
            subject = ordinal;
        }
        PatternRange range = pattern->as.range;
        Value low = load_bits(g, subject.type, range.low);
        if (pattern_order(g->c, pattern->type, range.low, range.high) == 0) {
            test(g, subject, low, 0, misses);
        } else {
            test(g, subject, low, 5, misses);
            Value high = load_bits(g, subject.type, range.high);
            test(g, subject, high, 3, misses);
        }
        break;
    }
    case MATCH_VARIANT: {
        Value tag = slot(g, TY_INT);
        EMIT(g, GET_TAG, tag.reg, subject.reg, 0, 0);
        test(g, tag, load_constant(g, TY_INT, pattern->as.variant.tag), 0, misses);
        for (Id i = 0; i < pattern->as.variant.count; ++i) {
            const Pattern *child = &pattern->as.variant.fields[i];
            if (child->kind != MATCH_ANY) {
                Value field = extract_field(g, subject, i, child->type, child->pos);
                emit_pattern(g, child, field, misses, bindings);
            }
        }
        break;
    }
    }
}

Value compile_is_pattern(Generator *g, Expr *source, Value subject)
{
    if (!pattern_subject(g->c, subject.type))
        fail(g->c, source->pos, "is needs a scalar, enum, option or result");
    Pattern pattern = resolve_pattern(g, source, subject.type);
    PatternBindings bindings = {0};
    pattern_bindings(g->c, &pattern, &bindings);
    if (bindings.count)
        fail(g->c, bindings.data[0].pos, "Pattern bindings are not allowed in is expressions");

    Value result = load_constant(g, TY_BOOL, 0);
    Jumps misses = {0};
    emit_pattern(g, &pattern, subject, &misses, &bindings);
    Value yes = load_constant(g, TY_BOOL, 1);
    EMIT(g, COPY, result.reg, yes.reg, 0, 0);
    patch_list(g, &misses, 2);
    if (temporary_owner(g, subject))
        EMIT(g, DROP_OWNER, subject.reg, 0, 0, 0);
    return result;
}
