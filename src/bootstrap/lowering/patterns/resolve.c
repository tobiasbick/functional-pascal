/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#pattern-matching) */

#include "lowering/patterns/pattern.h"

static bool sum_type(const Type *type)
{
    return type && (type->kind == TY_OPTION || type->kind == TY_RESULT ||
                    (type->kind == TY_ENUM && !pattern_ordinal_enum(type)));
}

static Pattern variant(Generator *g, Expr *source, Id subject)
{
    Expr *head = source->kind == EX_CALL ? source->left : source;
    Reference ref = reference(g, head);
    Field payload, *fields = &payload;
    Id type, tag, count;
    if (!variant_info(g, ref, subject, &type, &tag, &fields, &count) || type != subject) {
        const Type *layout = type_at(g->c, subject);
        FpasBits value;
        if (layout->kind != TY_ENUM || source->kind == EX_CALL ||
            !scalar_constant(g, source, subject, &value) || value.low >= layout->variants.count)
            fail(g->c, source->pos, "Variant pattern does not match the subject type");
        tag = (Id)value.low;
        count = 0;
    }
    if (count != source->arguments.count)
        fail(g->c, source->pos, "Wrong number of payload patterns");
    if (count == 0 && source->kind == EX_CALL)
        fail(g->c, source->pos, "A fieldless variant takes no payload pattern");

    Pattern *parts = count ? allocate(g->c, count, sizeof(*parts)) : NULL;
    bool *used = count ? allocate(g->c, count, sizeof(*used)) : NULL;
    for (Id i = 0; i < count; ++i) {
        Argument arg = source->arguments.data[i];
        bool named = source->arguments.data[0].name != NONE;
        if ((arg.name != NONE) != named)
            fail(g->c, arg.value->pos, "Use either named or positional payload patterns");
        Id index = argument_index(g->c, arg, i, fields, count);
        if (used[index])
            fail(g->c, arg.value->pos, "Duplicate payload field in pattern");
        if (owned_type(g->c, fields[index].type) && arg.value->kind != PAT_WILD)
            fail(g->c, arg.value->pos, "An owned payload can only be ignored with _ in a pattern");
        used[index] = true;
        parts[index] = resolve_pattern(g, arg.value, fields[index].type);
    }
    return (Pattern){.kind = MATCH_VARIANT, .type = type, .pos = source->pos,
                     .as.variant = {.tag = tag, .count = count, .fields = parts}};
}

Pattern resolve_pattern(Generator *g, Expr *source, Id subject)
{
    Pattern result = {.type = subject, .pos = source->pos};
    if (source->kind == PAT_WILD || source->kind == PAT_BIND) {
        if (source->kind == PAT_BIND) {
            Id declared = resolve_type(g->c, source->binding_type, generator_bindings(g), source->pos);
            if (canonical_type(g->c, declared) != canonical_type(g->c, subject))
                fail(g->c, source->pos, "Pattern binding type must match the matched value type");
            result.type = declared;
        }
        result.kind = source->kind == PAT_WILD ? MATCH_ANY : MATCH_BIND;
        result.as.name = source->name;
        return result;
    }
    const Type *layout = type_at(g->c, subject);
    bool range = source->kind == PAT_RANGE;
    if (sum_type(layout)) {
        if (range)
            fail(g->c, source->pos, "Only fieldless enums support variant ranges");
        return variant(g, source, subject);
    }
    if (!pattern_subject(g->c, subject))
        fail(g->c, source->pos, "Expected a wildcard or binding for this payload type");
    if (range && storage_type(g->c, subject) == TY_BOOL)
        fail(g->c, source->pos, "Boolean labels do not form ranges");

    Expr *low = range ? source->left : source;
    Expr *high = range ? source->right : source;
    result.kind = MATCH_RANGE;
    if (!scalar_constant(g, low, subject, &result.as.range.low))
        fail(g->c, low->pos, "Expected a compile-time pattern constant of the subject type");
    if (!range)
        result.as.range.high = result.as.range.low;
    else if (!scalar_constant(g, high, subject, &result.as.range.high))
        fail(g->c, high->pos, "Expected a compile-time pattern constant of the subject type");
    if (pattern_order(g->c, subject, result.as.range.low, result.as.range.high) > 0)
        fail(g->c, source->pos, "Inverted case range");
    return result;
}

const PatternBinding *pattern_binding(const PatternBindings *bindings, Id name)
{
    for (Id i = 0; i < bindings->count; ++i)
        if (bindings->data[i].name == name)
            return &bindings->data[i];
    return NULL;
}

void pattern_bindings(Compiler *c, const Pattern *pattern, PatternBindings *bindings)
{
    if (pattern->kind == MATCH_BIND) {
        if (pattern_binding(bindings, pattern->as.name))
            fail(c, pattern->pos, "Duplicate case binding %s", spelling(c, pattern->as.name));
        PatternBinding binding = {.name = pattern->as.name, .type = pattern->type,
                                  .pos = pattern->pos, .reg = NONE};
        PUSH(c, *bindings, binding);
    } else if (pattern->kind == MATCH_VARIANT) {
        for (Id i = 0; i < pattern->as.variant.count; ++i)
            pattern_bindings(c, &pattern->as.variant.fields[i], bindings);
    }
}
