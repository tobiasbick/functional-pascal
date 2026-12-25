/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "lowering/patterns/pattern.h"

static void pattern_types(Generator *g, Expr *pattern, Id subject)
{
    if (pattern->kind == PAT_BIND) {
        add_local(g, pattern->name, (Value){subject, NONE}, false, false);
        return;
    }
    if (pattern->kind != EX_CALL)
        return;
    Field payload, *fields = &payload;
    Id type, tag, count;
    Reference ref = reference(g, pattern->left);
    if (!variant_info(g, ref, subject, &type, &tag, &fields, &count) ||
        type != subject || pattern->arguments.count != count)
        return;
    for (Id i = 0; i < count; ++i) {
        Argument arg = pattern->arguments.data[i];
        Id index = argument_index(g->c, arg, i, fields, count);
        pattern_types(g, arg.value, fields[index].type);
    }
}

Id selection_hint(Generator *g, Selection *select, Id expected, bool defaults)
{
    if (expected != NONE)
        return expected;
    Id subject = default_hint(g, select->subject);
    for (Id i = 0; i < select->arms.count; ++i) {
        Arm *arm = &select->arms.data[i];
        Id scope = g->locals.count;
        if (subject != NONE)
            pattern_types(g, arm->patterns.data[0], subject);
        Id result = defaults ? default_hint(g, arm->value) : hint(g, arm->value, NONE);
        g->locals.count = scope;
        if (result != NONE)
            return result;
    }
    return select->otherwise ? (defaults ? default_hint(g, select->otherwise) : hint(g, select->otherwise, NONE)) : NONE;
}

static void result_arm(Generator *g, Expr *expr, Value *output, Id expected)
{
    Value result = evaluate(g, expr, output->type != NONE ? output->type : expected);
    if (output->type == NONE)
        *output = slot(g, result.type);
    store_window(g, output->reg, result, expr->pos);
}

static const char *case_domain(Compiler *c, Id subject)
{
    const Type *type = type_at(c, subject);
    if (type) {
        switch (type->kind) {
        case TY_OPTION: return "Option";
        case TY_RESULT: return "Result";
        case TY_ENUM: return "Enum";
        case TY_SUBRANGE: return "Subrange";
        }
    }
    return storage_type(c, subject) == TY_BOOL ? "Boolean" : NULL;
}

static void finish_coverage(Generator *g, Selection *select, Id subject, Position pos,
                            const PatternList *earlier, size_t *work)
{
    const char *domain = case_domain(g->c, subject);
    if (select->else_pos.unit) {
        if (domain)
            fail(g->c, select->else_pos, "%s case cannot have else", domain);
        return;
    }
    if (!domain)
        fail(g->c, pos, "An integer or string case requires else");
    Pattern all = {.kind = MATCH_ANY, .type = subject, .pos = pos};
    if (pattern_covered(g->c, &all, earlier, work))
        return;

    switch (descriptor_kind(g, subject)) {
    case TY_OPTION:
        fail(g->c, pos, "Option case must cover Some and None");
    case TY_RESULT:
        fail(g->c, pos, "Result case must cover Ok and Error");
    case TY_ENUM:
        fail(g->c, pos, pattern_ordinal_enum(type_at(g->c, subject)) ?
             "Enum case must cover every variant" : "Enum case must cover every variant and all payload combinations");
    case TY_SUBRANGE:
        fail(g->c, pos, "Subrange case must cover every value in the range");
    default:
        fail(g->c, pos, "Boolean case must cover true and false");
    }
}

static void match_bindings(Generator *g, const Pattern *pattern, Value subject, PatternBindings *shared,
                           bool first)
{
    PatternBindings bindings = {0};
    pattern_bindings(g->c, pattern, &bindings);
    if (first) {
        for (Id i = 0; i < bindings.count; ++i)
            bindings.data[i].reg = pattern->kind == MATCH_BIND ? subject.reg :
                                   slot(g, bindings.data[i].type).reg;
        *shared = bindings;
        return;
    }

    bool equal = shared->count == bindings.count;
    for (Id i = 0; equal && i < bindings.count; ++i) {
        PatternBinding actual = bindings.data[i];
        const PatternBinding *expected = pattern_binding(shared, actual.name);
        equal = expected && expected->type == actual.type;
    }
    if (!equal)
        fail(g->c, pattern->pos, "%s alternatives must bind the same payload name and type",
             case_domain(g->c, subject.type) ? case_domain(g->c, subject.type) : "Case");
}

static void compile_arm(Generator *g, Arm *arm, Value subject, Value *output, Id expected, bool values,
                        PatternList *earlier, size_t *work, Jumps *end)
{
    PatternBindings bindings = {0};
    Jumps matches = {0};
    Id previous = earlier->count;
    for (Id i = 0; i < arm->patterns.count; ++i) {
        Pattern *pattern = allocate(g->c, 1, sizeof(*pattern));
        *pattern = resolve_pattern(g, arm->patterns.data[i], subject.type);
        if (pattern->kind == MATCH_BIND && (!arm->guard || arm->patterns.count != 1))
            fail(g->c, pattern->pos, "A case binding needs a guard and must be the only label of its arm");
        if (pattern_covered(g->c, pattern, earlier, work))
            fail(g->c, pattern->pos, "Case label is already covered");
        PUSH(g->c, *earlier, pattern);
        match_bindings(g, pattern, subject, &bindings, i == 0);

        Jumps misses = {0};
        emit_pattern(g, pattern, subject, &misses, &bindings);
        PUSH(g->c, matches, pc(g));
        jump_to(g, NONE);
        patch_list(g, &misses, 2);
    }
    if (arm->guard)
        earlier->count = previous;

    Id no_match = pc(g);
    jump_to(g, NONE);
    patch_list(g, &matches, 0);
    Id scope = g->locals.count;
    for (Id i = 0; i < bindings.count; ++i) {
        PatternBinding bind = bindings.data[i];
        check_binding_name(g, bind.name, bind.pos);
        add_local(g, bind.name, (Value){bind.type, bind.reg}, false, false);
    }
    Id guard = NONE;
    if (arm->guard) {
        Value condition = evaluate(g, arm->guard, TY_BOOL);
        guard = pc(g);
        branch_to(g, condition, guard + 1, NONE);
    }
    if (values)
        result_arm(g, arm->value, output, expected);
    else
        compile_block(g, arm->body);
    g->locals.count = scope;
    PUSH(g->c, *end, pc(g));
    jump_to(g, NONE);
    patch(g, no_match, 0, pc(g));
    if (guard != NONE)
        patch(g, guard, 2, pc(g));
}

Value compile_selection(Generator *g, Selection *select, Id expected, bool values, Position pos)
{
    if (values && expected == NONE)
        expected = selection_hint(g, select, NONE, false);
    Value subject = evaluate(g, select->subject, NONE);
    if (!pattern_subject(g->c, subject.type))
        fail(g->c, pos, "case needs a scalar, enum, option or result");

    Id cleanups = g->cleanups;
    if (temporary_owner(g, subject)) {
        EMIT(g, CLEANUP_PUSH, subject.reg, 0, 0, 0);
        ++g->cleanups;
    }
    Value output = {NONE, NONE};
    Jumps end = {0};
    PatternList earlier = {0};
    size_t work = 2u * 1024u * 1024u;
    for (Id i = 0; i < select->arms.count; ++i)
        compile_arm(g, &select->arms.data[i], subject, &output, expected, values, &earlier, &work, &end);
    finish_coverage(g, select, subject.type, pos, &earlier, &work);
    if (select->otherwise)
        result_arm(g, select->otherwise, &output, expected);
    else if (select->default_body)
        compile_block(g, select->default_body);
    else
        raise_literal(g, "Exhaustive case did not match");
    patch_list(g, &end, 0);
    cleanup_to(g, cleanups);
    g->cleanups = cleanups;
    return output;
}
