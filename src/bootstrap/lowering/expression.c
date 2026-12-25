/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"
#include "text/utf8.h"
#include <string.h>

static Value format_argument(Generator *g, Expr *expr, Id expected, Type *argument)
{
    Value item = evaluate(g, expr, NONE);
    if (item.type == expected)
        return item;
    for (Id tag = 0; tag < argument->variants.count; ++tag) {
        Variant *variant = &argument->variants.data[tag];
        if (variant->fields.count == 2 && complex_value(g, item.type) &&
            strcmp(spelling(g->c, variant->name), "ComplexValue") == 0) {
            Value re = slot(g, FPAS_TYPE_FLOAT64);
            Value im = slot(g, FPAS_TYPE_FLOAT64);
            EMIT(g, GET_FIELD, re.reg, item.reg, 0, 0);
            EMIT(g, GET_FIELD, im.reg, item.reg, 1, 0);
            Value result = slot(g, expected);
            EMIT(g, MAKE_VARIANT, result.reg, tag, re.reg, 2);
            return result;
        }
        if (variant->fields.count == 1 && variant->fields.data[0].type == item.type) {
            Value result = slot(g, expected);
            EMIT(g, MAKE_VARIANT, result.reg, tag, item.reg, 1);
            return result;
        }
    }
    fail(g->c, expr->pos, "Expected a primitive format argument or Std.Math.Complex.Value");
}

static Value aggregate(Generator *g, Expr *expr, Id expected)
{
    Id type = hint(g, expr, expected);
    if (type == NONE)
        type = default_hint(g, expr);
    Type *layout = type_at(g->c, type);
    if (!layout || (layout->kind != TY_ARRAY && layout->kind != TY_DICT))
        fail(g->c, expr->pos, "Empty collection needs a declared type");
    Id count = expr->arguments.count;
    Type *argument = type_at(g->c, layout->first);
    bool formatting = layout->kind == TY_ARRAY && argument && argument->kind == TY_ENUM &&
        argument->unit && argument->unit->import_name != NONE &&
        !strcmp(spelling(g->c, argument->unit->import_name), "Std.Text.Format") &&
        !strcmp(spelling(g->c, argument->name), "Argument");
    Id base = count ? g->fn->registers.count : 0;
    if (layout->kind == TY_DICT && !satisfies_constraint(g->c, layout->first, CONSTRAINT_EQUATABLE))
        fail(g->c, expr->pos, "Dictionary keys must have an Equatable type");
    for (Id i = 0; i < count; ++i)
        slot(g, layout->kind == TY_DICT && i % 2 ? layout->second : layout->first);
    for (Id i = 0; i < count; ++i) {
        Id element_type = layout->kind == TY_DICT && i % 2 ? layout->second : layout->first;
        Value element = formatting ? format_argument(g, expr->arguments.data[i].value, element_type, argument)
                                   : evaluate(g, expr->arguments.data[i].value, element_type);
        store_window(g, base + i, element, expr->arguments.data[i].value->pos);
    }
    Value dest = slot(g, type);
    EMIT(g, MAKE_AGGREGATE, dest.reg, base, count, 0);
    return dest;
}

static Value conditional(Generator *g, Expr *expr, Id expected)
{
    Id type = hint(g, expr, expected);
    Value cond = evaluate(g, expr->left, TY_BOOL);
    uint32_t branch = pc(g);
    branch_to(g, cond, branch + 1, NONE);
    Value yes = evaluate(g, expr->right, type);
    Value dest = slot(g, yes.type);
    store_window(g, dest.reg, yes, expr->right->pos);
    uint32_t skip = pc(g);
    jump_to(g, NONE);
    patch(g, branch, 2, pc(g));
    Value no = evaluate(g, expr->third, dest.type);
    store_window(g, dest.reg, no, expr->third->pos);
    patch(g, skip, 0, pc(g));
    return dest;
}

Value evaluate_receiver(Generator *g, Expr *expr, Id expected)
{
    Expr *argument = g->borrow_argument;
    g->borrow_argument = expr->kind == EX_FIELD ? expr : NULL;
    Value base = evaluate(g, expr, expected);
    g->borrow_argument = argument;
    return base;
}

void finish_read(Generator *g, Value receiver, Id count)
{
    if (temporary_owner(g, receiver))
        EMIT(g, DROP_OWNER, receiver.reg, 0, 0, 0);
    end_borrows_to(g, count);
    g->borrows.count = count;
}

static Value borrow_component(Generator *g, Expr *expr, Value base, Id selector, Id type)
{
    bool field = expr->kind == EX_FIELD;
    if (g->borrow_argument != expr || temporary_owner(g, base) ||
        (!field && descriptor_kind(g, base.type) != TY_ARRAY))
        fail(g->c, expr->pos, field ? "Cannot copy an owned field from a resource" :
                                     "Cannot copy an owned element from a collection");
    Id dest = reg(g, type, FPAS_ROLE_BORROW);
    instruction(g, field ? FPAS_OP_GET_FIELD : FPAS_OP_GET_INDEX, dest, base.reg, selector, 0);
    PUSH(g->c, g->borrows, ((Borrow){dest, NULL}));
    return (Value){type, dest};
}

static Value member(Generator *g, Expr *expr, Id expected)
{
    uint64_t bits;
    Id runtime = runtime_constant(g, expr, &bits);
    if (runtime != NONE)
        return load_constant(g, runtime, bits);
    Id described = reflection_literal_type(g, expr);
    if (described != NONE)
        return reflection_literal(g, expr, described);
    Reference ref = reference(g, expr);
    if (ref.kind == REF_ROUTINE) {
        Function *fn = specialize(g, g->c->routine_symbols.data[ref.id], expr, NULL, ref.tag, expected, true, false);
        return make_closure(g, fn, expr->pos);
    }
    if (ref.kind == REF_BUILTIN && ref.id == BI_ARRAY_GENERATE_PARALLEL)
        fail(g->c, expr->pos, "Call array.GenerateParallel directly so its Item effects can be checked");
    if (ref.kind == REF_BUILTIN &&
        (ref.id == BI_CHR || ref.id == BI_SOME || ref.id == BI_OK || ref.id == BI_ERROR ||
         ref.id == BI_ARRAY_FILL || ref.id == BI_ARRAY_GENERATE))
        return builtin_callable(g, expr, ref.id, expected);
    if (ref.kind == REF_LOCAL || ref.kind == REF_GLOBAL) {
        if (reference_type(g, ref) == NONE)
            fail(g->c, expr->pos, "Binding type is not known before its initializer");
        return read_binding(g, ref, expr->pos);
    }
    if (ref.kind == REF_VARIANT || ref.kind == REF_VARIANT_TEMPLATE ||
        (ref.kind == REF_BUILTIN && ref.id == BI_NONE))
        return construct_variant(g, expr, ref, expected);
    if (expr->kind != EX_FIELD || ref.kind != REF_NONE)
        fail(g->c, expr->pos, "Unknown value %s", spelling(g->c, expr->name));
    Id borrows = g->borrows.count;
    Value parent = evaluate_receiver(g, expr->left, NONE);
    Id index = field_index(g, parent.type, expr->name, expr->pos);
    Id type = type_at(g->c, parent.type)->fields.data[index].type;
    if (owned_type(g->c, type))
        return borrow_component(g, expr, parent, index, type);
    Value result = extract_field(g, parent, index, type, expr->pos);
    finish_read(g, parent, borrows);
    return result;
}

static Value emit_value(Generator *g, Expr *expr, Id expected)
{
    switch (expr->kind) {
    case EX_REAL:
        if (storage_type(g->c, expected) >= FPAS_TYPE_INT8 && storage_type(g->c, expected) <= FPAS_TYPE_UINT128)
            fail(g->c, expr->pos, "A fractional literal needs a floating-point or decimal type");
        /* fall through */
    case EX_INT:
        return numeric_literal(g, expr, expected, false);
    case EX_BOOL:
        return load_constant(g, TY_BOOL, expr->integer);
    case EX_TEXT:
        if (expected == TY_CHAR) {
            FpasString text = g->c->strings.data[expr->name];
            uint32_t scalar;
            size_t width = fpas_decode_scalar((const uint8_t *)text.bytes, text.length, &scalar);
            if (width == 0 || width != text.length)
                fail(g->c, expr->pos, "A char literal must contain exactly one Unicode scalar");
            return load_constant(g, TY_CHAR, scalar);
        }
        return load_constant(g, TY_STRING, expr->name);
    case EX_NAME: case EX_FIELD:
        return member(g, expr, expected);
    case EX_CALL:
        return evaluate_call(g, expr, expected);
    case EX_CAST:
        return evaluate_cast(g, expr, resolve_type(g->c, expr->name, generator_bindings(g), expr->pos));
    case EX_LAMBDA:
        return make_closure(g, specialize_lambda(g, expr->routine), expr->pos);
    case EX_TRY:
        return propagate(g, expr);
    case EX_ARRAY: case EX_DICT:
        return aggregate(g, expr, expected);
    case EX_INDEX: {
        Value base = g->borrow_argument == expr ? evaluate_receiver(g, expr->left, NONE)
                                                : evaluate(g, expr->left, NONE);
        if (bit_storage(g->c, base.type) != NONE) {
            BitSelection selection = compile_bit_selection(g, expr, base.type);
            return read_bits(g, base, &selection);
        }
        if (expr->third) {
            Value first, past;
            array_bounds(g, expr, base, &first, &past);
            Value count = slot(g, TY_INT);
            EMIT(g, SUB, count.reg, past.reg, first.reg, 0);
            Value result = slot(g, base.type);
            EMIT(g, ARRAY_SLICE, result.reg, base.reg, first.reg, count.reg);
            return result;
        }
        if (base.type == TY_BOOL)
            fail(g->c, expr->pos, "A bit value cannot be indexed");
        Id key;
        Id type = indexed_type(g, base.type, &key, expr->pos);
        Value index = evaluate(g, expr->right, key);
        if (owned_type(g->c, type))
            return borrow_component(g, expr, base, index.reg, type);
        Value dest = {type, reg(g, type, FPAS_ROLE_VALUE)};
        EMIT(g, GET_INDEX, dest.reg, base.reg, index.reg, 0);
        return dest;
    }
    case EX_UNARY: case EX_BINARY:
        return evaluate_operator(g, expr, expected);
    case EX_IF:
        return conditional(g, expr, expected);
    case EX_CASE:
        return compile_selection(g, expr->selection, expected, true, expr->pos);
    case EX_WITH: {
        Value value = evaluate(g, expr->left, expected);
        if (owned_type(g->c, value.type))
            fail(g->c, expr->pos, "with cannot copy a resource record");
        for (Id i = 0; i < expr->arguments.count; ++i) {
            Argument arg = expr->arguments.data[i];
            Id index = field_index(g, value.type, arg.name, arg.value->pos);
            Id type = type_at(g->c, value.type)->fields.data[index].type;
            Value field = evaluate(g, arg.value, type);
            EMIT(g, REPLACE_FIELD, value.reg, value.reg, index, field.reg);
        }
        return value;
    }
    default:
        fail(g->c, expr->pos, "Expected a value");
    }
}

Value evaluate(Generator *g, Expr *expr, Id expected)
{
    if (++g->depth > 256)
        fail(g->c, expr->pos, "Expression is too deeply nested");
    Value value = emit_value(g, expr, expected);
    --g->depth;
    return typed(g, expr, value, expected);
}
