/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

#include <string.h>

static Call target(Generator *g, Expr *expr, Id expected, bool probe)
{
    Expr *callee = expr->left;
    Call call = {.reference = reference(g, callee), .layout = NONE};
    call.reference = infer_constructor(g, call.reference, expr, expected, probe);
    Id owner = call.reference.tag;
    Function *routine = call.reference.kind == REF_ROUTINE ? g->c->routine_symbols.data[call.reference.id] : NULL;
    if (call.reference.kind == REF_NONE && callee->kind == EX_FIELD) {
        Reference base = reference(g, callee->left);
        if (base.kind == REF_TYPE) {
            Type *param = type_at(g->c, base.id);
            if (param && param->kind == TY_PARAMETER) {
                for (Id i = 0; !routine && i < param->requirements.count; ++i)
                    routine = find_method(type_at(g->c, param->requirements.data[i])->declaration, callee->name, false);
                if (!routine)
                    fail(g->c, callee->pos, "No static constraint method %s", spelling(g->c, callee->name));
                call.routine = specialize(g, routine, expr, NULL, base.id, expected, false, probe);
                call.layout = call.routine ? call.routine->type : NONE;
                return call;
            }
        }
        owner = hint(g, callee->left, NONE);
        Type *type = type_at(g->c, owner);
        TypeDeclaration *owner_decl = type ? type->declaration : NULL;
        if (type && type->kind == TY_RECORD)
            routine = find_method(type->declaration, callee->name, true);
        else if (type && type->kind == TY_PARAMETER && type->requirements.count) {
            for (Id i = 0; !routine && i < type->requirements.count; ++i) {
                TypeDeclaration *req_decl = type_at(g->c, type->requirements.data[i])->declaration;
                routine = find_method(req_decl, callee->name, true);
                if (routine)
                    owner_decl = req_decl;
            }
            if (!routine)
                fail(g->c, callee->pos, "No constraint on %s declares %s",
                     spelling(g->c, type->name), spelling(g->c, callee->name));
        }
        if (routine && !routine->visible && !in_record_unit(g, owner_decl))
            fail(g->c, callee->pos, "Private method %s", spelling(g->c, callee->name));
        if (routine)
            call.receiver = callee->left;
    }
    if (routine) {
        call.routine = specialize(g, routine, expr, call.receiver, owner, expected, false, probe);
        if (call.routine)
            call.layout = call.routine->type;
        return call;
    }
    if (call.reference.kind != REF_NONE) {
        call.layout = reference_type(g, call.reference);
        return call;
    }
    if (callee->kind == EX_FIELD) {
        call.layout = field_type(g, owner, callee->name);
        if (call.layout != NONE) {
            (void)field_index(g, owner, callee->name, callee->pos);
            return call;
        }

        const char *name = spelling(g->c, callee->name);
        call.receiver = callee->left;
        call.layout = owner;
        if (strcmp(name, "Length") == 0) call.reference = (Reference){REF_BUILTIN, BI_LENGTH, 0};
        if (strcmp(name, "ToUtf8Bytes") == 0) call.reference = (Reference){REF_BUILTIN, BI_UTF8, 0};
        if (strcmp(name, "Unwrap") == 0) call.reference = (Reference){REF_BUILTIN, BI_UNWRAP, 0};
        if (strcmp(name, "IsOk") == 0 && descriptor_kind(g, owner) != TY_RECORD)
            call.reference = (Reference){REF_BUILTIN, BI_IS_OK, 0};
        Id operation = reflection_member(g, owner, name);
        if (operation != NONE)
            call.reference = (Reference){REF_BUILTIN, operation, 0};
        if (call.reference.kind == REF_NONE)
            call.layout = NONE;
    } else {
        call.layout = hint(g, callee, NONE);
    }
    return call;
}

bool variant_info(Generator *g, Reference ref, Id expected, Id *type, Id *tag, Field **fields, Id *count)
{
    *type = expected;
    *count = 0;
    if (ref.kind == REF_VARIANT_TEMPLATE) {
        Type *layout = type_at(g->c, expected);
        if (!layout || layout->declaration != g->c->declarations.data[ref.id])
            return false;
        ref = (Reference){REF_VARIANT, expected, ref.tag};
    }
    if (ref.kind == REF_VARIANT) {
        Variant *variant = &type_at(g->c, ref.id)->variants.data[ref.tag];
        *type = ref.id;
        *tag = ref.tag;
        *fields = variant->fields.data;
        *count = variant->fields.count;
        return true;
    }
    if (ref.kind != REF_BUILTIN)
        return false;
    Type *sum = type_at(g->c, expected);
    if (ref.id == BI_NONE && sum && sum->kind == TY_OPTION) {
        *tag = 0;
        return true;
    }
    if (sum && ((ref.id == BI_SOME && sum->kind == TY_OPTION) ||
                ((ref.id == BI_OK || ref.id == BI_ERROR) && sum->kind == TY_RESULT))) {
        *tag = ref.id == BI_OK ? 0 : 1;
        *count = 1;
        Id child = ref.id == BI_ERROR ? sum->second : sum->first;
        (*fields)[0] = (Field){.name = name_id(g->c, "Value"), .type = child};
        return true;
    }
    return false;
}

Id call_type(Generator *g, Expr *expr, Id expected)
{
    Id runtime = runtime_call_type(g, expr);
    if (runtime != NONE)
        return runtime;
    Call call = target(g, expr, expected, true);
    if (call.reference.kind == REF_TYPE || call.reference.kind == REF_VARIANT)
        return call.reference.id;
    if (call.reference.kind == REF_BUILTIN) {
        if (call.reference.id >= BI_REFLECT_ONE)
            return reflection_call_type(g, expr, call.reference.id, true);
        if (call.reference.id >= BI_ARRAY_FILL)
            return intrinsic_call_type(g, expr, call.reference.id, expected, true);
        if (call.reference.id == BI_SOME && expected == NONE && expr->arguments.count == 1) {
            Id element = hint(g, expr->arguments.data[0].value, NONE);
            return element == NONE ? NONE : compound(g->c, TY_OPTION, element, 0);
        }
        return builtin_type(g, call.reference.id, call.layout, expected);
    }
    Type *signature_type = type_at(g->c, call.layout);
    return signature_type && signature_type->kind == TY_CALL ? signature_type->first : NONE;
}

Value construct_variant(Generator *g, Expr *expr, Reference ref, Id expected)
{
    Field part, *fields = &part;
    Id type, tag, count;
    if (!variant_info(g, ref, expected, &type, &tag, &fields, &count))
        fail(g->c, expr->pos, "Variant needs a matching enum, option or result type");
    Id base = compile_arguments(g, expr, fields, count, NULL, true);
    Value result = slot(g, type);
    EMIT(g, MAKE_VARIANT, result.reg, tag, base, count);
    return result;
}

Value evaluate_call(Generator *g, Expr *expr, Id expected)
{
    Value runtime = compile_runtime_call(g, expr);
    if (runtime.type != NONE)
        return runtime;
    Call call = target(g, expr, expected, false);
    Reference ref = call.reference;
    if (ref.kind == REF_BUILTIN) {
        if (ref.id >= BI_REFLECT_ONE)
            return reflection_call(g, expr, ref.id, call.receiver);
        if (ref.id >= BI_ARRAY_FILL)
            return collection_call(g, expr, ref.id, expected);
        if (ref.id == BI_SOME && expected == NONE && expr->arguments.count == 1) {
            Id element = default_hint(g, expr->arguments.data[0].value);
            if (element != NONE)
                expected = compound(g->c, TY_OPTION, element, 0);
        }
        return evaluate_builtin(g, expr, ref.id, call.receiver, call.layout, expected);
    }
    if (ref.kind == REF_VARIANT)
        return construct_variant(g, expr, ref, expected);
    Type *layout = type_at(g->c, call.layout);
    if (ref.kind == REF_TYPE) {
        if (layout && layout->kind == TY_RECORD) {
            if (layout->declaration && layout->declaration->annotation)
                fail(g->c, expr->pos, "An annotation type cannot be constructed");
            Id base = compile_arguments(g, expr, layout->fields.data, layout->fields.count, layout, true);
            Value result = slot(g, ref.id);
            EMIT(g, MAKE_AGGREGATE, result.reg, base, layout->fields.count, 0);
            return result;
        }
        if (is_numeric(ref.id) || ref.id == TY_BOOL || ref.id == TY_STRING ||
            (layout && (layout->kind == TY_DISTINCT || layout->kind == TY_SUBRANGE)))
            fail(g->c, expr->pos, "Use cast value as Type for an explicit conversion");
        fail(g->c, expr->pos, "Unsupported construction");
    }
    if (!layout || layout->kind != TY_CALL)
        fail(g->c, expr->pos, "Expected a callable expression");
    Function *fn = call.routine;
    bool captures = false;
    for (Id i = 0; fn && i < fn->captures.count; ++i)
        captures |= !fn->captures.data[i].unavailable;
    bool direct = fn && !captures;
    Id target_id = direct ? fn->index : fn ? make_closure(g, fn, expr->pos).reg : evaluate(g, expr->left, call.layout).reg;
    Field *fields = fn ? fn->parameters.data : layout->fields.data;
    Id count = layout->fields.count;
    Expr args = *expr;
    if (fn && fn->instance) {
        args.arguments.data = NULL;
        args.arguments.count = args.arguments.capacity = 0;
        PUSH(g->c, args.arguments, ((Argument){.name = NONE, .borrow = fields[0].borrow, .value = call.receiver}));
        for (Id i = 0; i < expr->arguments.count; ++i)
            PUSH(g->c, args.arguments, expr->arguments.data[i]);
    }
    Id cleanups = g->cleanups, borrows = g->borrows.count;
    Id base = compile_arguments(g, &args, fields, count, NULL, false);
    Value result = layout->first == TY_VOID ? (Value){TY_VOID, NONE} : slot(g, layout->first);
    instruction(g, direct ? FPAS_OP_CALL : FPAS_OP_CALL_VALUE, result.reg, target_id, base, count);
    end_borrows_to(g, borrows);
    g->borrows.count = borrows;
    cleanup_to(g, cleanups);
    g->cleanups = cleanups;
    return result;
}
