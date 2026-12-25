/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

#include <string.h>

static bool factory(Id bi)
{
    return bi >= BI_ARRAY_FILL && bi <= BI_ARRAY_GENERATE_PARALLEL;
}

static void factory_parameters(Compiler *c, Id bi, Field *fields)
{
    fields[0] = (Field){.name = name_id(c, "Count"), .type = TY_INT};
    fields[1] = (Field){.name = name_id(c, bi == BI_ARRAY_FILL ? "Value" : "Item")};
}

static Id callback_type(Compiler *c, Id element)
{
    Function fn = {.result = element};
    PUSH(c, fn.parameters, ((Field){.type = TY_INT}));
    return signature(c, &fn);
}

static Expr *collection_input(Generator *g, Expr *call, const char *name)
{
    Id label = name_id(g->c, name);
    Expr *positional = NULL;
    for (Id i = 0; i < call->arguments.count; ++i) {
        Argument arg = call->arguments.data[i];
        if (arg.name == label)
            return arg.value;
        if (arg.name == NONE && !positional)
            positional = arg.value;
    }
    return positional;
}

static const char *collection_name(Generator *g, Expr *call)
{
    return strcmp(spelling(g->c, call->left->name), "SliceBytes") == 0 ? "Data" : "Items";
}

Id intrinsic_call_type(Generator *g, Expr *expr, Id bi, Id expected, bool probe)
{
    if (bi == BI_STRING_HASH)
        return TY_UINT;
    if (bi == BI_STRING_FROM_UTF8)
        return TY_STRING;
    if (bi == BI_STRING_TRY_FROM_UTF8)
        return compound(g->c, TY_OPTION, TY_STRING, 0);
    if (!factory(bi)) {
        Expr *source = collection_input(g, expr, collection_name(g, expr));
        if (!source)
            return NONE;
        Id collection = hint(g, source, NONE);
        Type *type = type_at(g->c, collection);
        return bi == BI_DICT_LOOKUP && type && type->kind == TY_DICT ?
               compound(g->c, TY_OPTION, type->second, 0) : collection;
    }
    if (descriptor_kind(g, expected) == TY_ARRAY)
        return expected;
    if (expr->arguments.count != 2)
        return NONE;
    Field fields[2];
    factory_parameters(g->c, bi, fields);
    Id next = 0;
    bool filled[2] = {false};
    for (Id i = 0; i < 2; ++i) {
        Argument arg = expr->arguments.data[i];
        Id index = argument_index(g->c, arg, next, fields, 2);
        filled[index] = true;
        while (next < 2 && filled[next])
            ++next;
        if (index != 1)
            continue;
        Id element = probe ? hint(g, arg.value, NONE) : default_hint(g, arg.value);
        if (bi != BI_ARRAY_FILL) {
            Type *callback = type_at(g->c, element);
            if (!callback || callback->kind != TY_CALL)
                return NONE;
            element = callback->first;
        }
        if (element != NONE && element != TY_VOID)
            return compound(g->c, TY_ARRAY, element, 0);
    }
    return NONE;
}

static Value emit_factory(Generator *g, Id bi, Id array, Id base, Position pos)
{
    Id element = type_at(g->c, array)->first;
    bool owned = owned_type(g->c, element);
    Value checked = slot(g, FPAS_TYPE_UINT64);
    EMIT(g, CONVERT, checked.reg, base, 0, 0);
    if (bi == BI_ARRAY_GENERATE_PARALLEL) {
        if (owned)
            fail(g->c, pos, "array.GenerateParallel requires a non-owning element type");
        Value result = slot(g, array);
        Id at = EMIT(g, GENERATE_PARALLEL, result.reg, base + 1, base, 0);
        if (!g->fn->checking)
            PUSH(g->c, g->c->generators, ((ContractUse){.fn = g->fn, .pos = pos, .first_code = at, .last_code = at + 1}));
        return result;
    }
    bool generate = bi == BI_ARRAY_GENERATE;
    if (owned && !generate)
        fail(g->c, pos, "array.CreateFilled cannot copy a resource element type");
    Value result = slot(g, array);
    EMIT(g, MAKE_AGGREGATE, result.reg, 0, 0, 0);
    Value index = load_constant(g, TY_INT, 0);
    Value one = load_constant(g, TY_INT, 1);
    Value test = slot(g, TY_BOOL);
    Id top = pc(g);
    EMIT(g, COMPARE, test.reg, index.reg, base, 2);
    Id more = pc(g);
    branch_to(g, test, more + 1, NONE);
    Value value = {element, base + 1};
    if (generate) {
        value = slot(g, element);
        EMIT(g, CALL_VALUE, value.reg, base + 1, index.reg, 1);
    }
    if (owned) {
        Value updated = slot(g, array);
        EMIT(g, APPEND_OWNED, updated.reg, result.reg, value.reg, 0);
        EMIT(g, MOVE_OWNED, result.reg, updated.reg, 0, 0);
    } else {
        /* The callback cannot see the factory's private accumulator. */
        EMIT(g, APPEND_ITEM, result.reg, result.reg, value.reg, 0);
    }
    EMIT(g, ADD, index.reg, index.reg, one.reg, 0);
    jump_to(g, top);
    patch(g, more, 2, pc(g));
    return result;
}

static Value native_collection(Generator *g, Expr *expr, Id bi)
{
    if (bi == BI_STRING_HASH) {
        if (expr->arguments.count != 1u)
            fail(g->c, expr->pos, "Wrong number of collection arguments");
        Field fields[] = {{.name = name_id(g->c, "Key"), .type = TY_STRING}};
        Id base = compile_arguments(g, expr, fields, 1, NULL, false);
        Value result = slot(g, TY_UINT);
        instruction(g, FPAS_OP_STRING_HASH, result.reg, base, 0, 0);
        return result;
    }
    if (bi == BI_STRING_FROM_UTF8 || bi == BI_STRING_TRY_FROM_UTF8) {
        if (expr->arguments.count != 3u)
            fail(g->c, expr->pos, "Wrong number of collection arguments");
        Field fields[] = {{.name = name_id(g->c, "Data"), .type = g->c->bytes},
                          {.name = name_id(g->c, "Start"), .type = TY_INT},
                          {.name = name_id(g->c, "Count"), .type = TY_INT}};
        Id base = compile_arguments(g, expr, fields, 3, NULL, false);
        Id res_type = bi == BI_STRING_TRY_FROM_UTF8 ? compound(g->c, TY_OPTION, TY_STRING, 0) : TY_STRING;
        Value result = slot(g, res_type);
        instruction(g, FPAS_OP_STRING_FROM_UTF8, result.reg, base, base + 1, base + 2);
        return result;
    }
    bool slice = bi == BI_ARRAY_SLICE;
    if (expr->arguments.count != (slice ? 3u : 2u))
        fail(g->c, expr->pos, "Wrong number of collection arguments");
    const char *name = collection_name(g, expr);
    Expr *source = collection_input(g, expr, name);
    Id collection = source ? default_hint(g, source) : NONE;
    Type *type = type_at(g->c, collection);
    Id kind = slice ? (Id)TY_ARRAY : (Id)TY_DICT;
    if (!type || type->kind != kind || owned_type(g->c, collection))
        fail(g->c, expr->pos, "Collection operation requires a matching non-owning collection");
    const char *key = slice ? (strcmp(name, "Data") == 0 ? "Offset" : "Start") : "Key";
    Field fields[] = {{.name = name_id(g->c, name), .type = collection},
                      {.name = name_id(g->c, key), .type = slice ? TY_INT : type->first},
                      {.name = name_id(g->c, "Count"), .type = TY_INT}};
    Id base = compile_arguments(g, expr, fields, slice ? 3 : 2, NULL, false);
    Value result = slot(g, bi == BI_DICT_LOOKUP ? compound(g->c, TY_OPTION, type->second, 0) : collection);
    uint16_t op = slice ? FPAS_OP_ARRAY_SLICE : bi == BI_DICT_LOOKUP ? FPAS_OP_DICT_TRY_GET : FPAS_OP_DICT_REMOVE;
    instruction(g, op, result.reg, base, base + 1, slice ? base + 2 : 0);
    return result;
}

Value collection_call(Generator *g, Expr *expr, Id bi, Id expected)
{
    if (!factory(bi))
        return native_collection(g, expr, bi);
    Id array = intrinsic_call_type(g, expr, bi, expected, false);
    Type *type = type_at(g->c, array);
    if (!type || type->kind != TY_ARRAY)
        fail(g->c, expr->pos, "Cannot infer the array factory element type");
    Field fields[2];
    factory_parameters(g->c, bi, fields);
    fields[1].type = bi == BI_ARRAY_FILL ? type->first : callback_type(g->c, type->first);
    Id base = compile_arguments(g, expr, fields, 2, NULL, false);
    return emit_factory(g, bi, array, base, expr->pos);
}

Value builtin_callable(Generator *g, Expr *expr, Id bi, Id expected)
{
    if (bi == BI_CHR && expected == NONE)
        expected = code_point_signature(g->c);
    Type *layout = type_at(g->c, expected);
    if (!layout || layout->kind != TY_CALL)
        fail(g->c, expr->pos, "A generic intrinsic value needs an expected callable type");
    Id count = factory(bi) ? 2 : 1;
    if (layout->fields.count != count)
        fail(g->c, expr->pos, "Intrinsic does not match the expected callable type");
    for (Id i = 0; i < count; ++i)
        if (layout->fields.data[i].borrow || layout->fields.data[i].resource)
            fail(g->c, expr->pos, "Intrinsic requires non-borrowed value parameters");

    Type *returned = type_at(g->c, layout->first);
    Function *fn = allocate(g->c, 1, sizeof(*fn));
    *fn = (Function){.unit = g->unit, .pos = expr->pos, .name = name_id(g->c, "<intrinsic>"),
                     .type = expected, .result = layout->first, .checking = g->fn->checking};
    Generator body = {.c = g->c, .unit = g->unit, .fn = fn};
    for (Id i = 0; i < count; ++i) {
        PUSH(g->c, fn->parameters, layout->fields.data[i]);
        reg(&body, fn->parameters.data[i].type, FPAS_ROLE_VALUE);
    }
    Value result;
    if (bi == BI_CHR) {
        if (canonical_type(g->c, expected) != canonical_type(g->c, code_point_signature(g->c)))
            fail(g->c, expr->pos, "string.FromCodePoint does not match the expected callable type");
        result = slot(&body, TY_STRING);
        EMIT(&body, STRING_CHR, result.reg, 0, 0, 0);
    } else if (factory(bi)) {
        if (!returned || returned->kind != TY_ARRAY || fn->parameters.data[0].type != TY_INT ||
            canonical_type(g->c, fn->parameters.data[1].type) !=
            canonical_type(g->c, bi == BI_ARRAY_FILL ? returned->first : callback_type(g->c, returned->first)))
            fail(g->c, expr->pos, "Array factory does not match the expected callable type");
        result = emit_factory(&body, bi, layout->first, 0, expr->pos);
    } else {
        Field payload, *fields = &payload;
        Id type, tag, parts;
        if (!variant_info(g, (Reference){REF_BUILTIN, bi, 0}, layout->first, &type, &tag, &fields, &parts) ||
            parts != 1 || fields[0].type != fn->parameters.data[0].type)
            fail(g->c, expr->pos, "Payload constructor parameter type does not match its return type");
        result = slot(&body, type);
        EMIT(&body, MAKE_VARIANT, result.reg, tag, 0, 1);
    }
    EMIT(&body, RETURN, result.reg, 0, 0, 0);
    fn->index = fn->checking ? NONE : function_add(g->c, fn);
    return make_closure(g, fn, expr->pos);
}

void array_bounds(Generator *g, Expr *slice, Value source, Value *first, Value *past)
{
    if (descriptor_kind(g, source.type) != TY_ARRAY)
        fail(g->c, slice->pos, "Only arrays and integers support slices");
    if (owned_type(g->c, source.type))
        fail(g->c, slice->pos, "Cannot slice an array of owned elements");
    Value low = evaluate(g, slice->right, TY_INT);
    Value high = evaluate(g, slice->third, TY_INT);
    *first = load_constant(g, TY_INT, 0);
    *past = load_constant(g, TY_INT, 0);
    Value test = slot(g, TY_BOOL);
    EMIT(g, COMPARE, test.reg, low.reg, high.reg, 3);
    uint32_t ordered = pc(g);
    branch_to(g, test, ordered + 1, NONE);
    Value length = slot(g, TY_INT);
    EMIT(g, LENGTH, length.reg, source.reg, 0, 0);
    EMIT(g, COMPARE, test.reg, low.reg, first->reg, 2);
    uint32_t negative = pc(g);
    branch_to(g, test, NONE, negative + 1);
    EMIT(g, COMPARE, test.reg, high.reg, length.reg, 2);
    uint32_t fits = pc(g);
    branch_to(g, test, NONE, fits + 1);
    patch(g, negative, 1, pc(g));
    raise_literal(g, "Array slice is out of range");
    patch(g, fits, 1, pc(g));
    EMIT(g, COPY, first->reg, low.reg, 0, 0);
    Value one = load_constant(g, TY_INT, 1);
    EMIT(g, ADD, past->reg, high.reg, one.reg, 0);
    patch(g, ordered, 2, pc(g));
}
