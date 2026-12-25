/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

Id arithmetic_type(Generator *g, Expr *expr, Id expected)
{
    Id left = hint(g, expr->left, expected);
    if (left != NONE)
        return left;
    Id right = hint(g, expr->right, expected);
    if (right != NONE)
        return right;
    left = default_hint(g, expr->left);
    right = default_hint(g, expr->right);
    if (left == FPAS_TYPE_FLOAT64 || right == FPAS_TYPE_FLOAT64)
        return FPAS_TYPE_FLOAT64;
    return left != NONE ? left : right != NONE ? right : expected;
}

static Id type_hint(Generator *g, Expr *expr, Id expected)
{
    switch (expr->kind) {
    case EX_INT: return is_numeric(storage_type(g->c, expected)) ? expected : NONE;
    case EX_REAL:
        return storage_type(g->c, expected) >= FPAS_TYPE_FLOAT16 &&
               storage_type(g->c, expected) <= FPAS_TYPE_DECIMAL ? expected : NONE;
    case EX_TEXT: return expected == TY_CHAR ? TY_CHAR : TY_STRING;
    case EX_BOOL: return TY_BOOL;
    case EX_NAME: case EX_FIELD: {
        uint64_t bits;
        Id runtime = runtime_constant(g, expr, &bits);
        if (runtime != NONE)
            return runtime;
        if (reflection_literal_type(g, expr) != NONE)
            return reflection_layout(g->c, "TypeInfo", expr->pos);
        Reference ref = reference(g, expr);
        if (ref.kind == REF_ROUTINE) {
            Function *fn = specialize(g, g->c->routine_symbols.data[ref.id], expr, NULL, ref.tag,
                                      expected, true, true);
            return fn ? fn->type : NONE;
        }
        if (ref.kind == REF_VARIANT_TEMPLATE) {
            Type *type = type_at(g->c, expected);
            return type && type->declaration == g->c->declarations.data[ref.id] ? expected : NONE;
        }
        if (ref.kind == REF_BUILTIN && ref.id == BI_CHR)
            return code_point_signature(g->c);
        if (ref.kind != REF_NONE)
            return ref.kind == REF_BUILTIN ? expected : reference_type(g, ref);
        if (expr->kind == EX_FIELD)
            return field_type(g, hint(g, expr->left, NONE), expr->name);
        return NONE;
    }
    case EX_INDEX: {
        Id parent = default_hint(g, expr->left);
        if (bit_storage(g->c, parent) != NONE)
            return bit_selection_type(g->c, parent, expr->third != NULL);
        if (expr->third && descriptor_kind(g, parent) == TY_ARRAY)
            return parent;
        if (expr->third)
            return NONE;
        if (parent == TY_STRING)
            return TY_CHAR;
        Type *type = type_at(g->c, parent);
        if (type && type->kind == TY_ARRAY) return type->first;
        if (type && type->kind == TY_DICT) return type->second;
        return NONE;
    }
    case EX_CALL:
        return call_type(g, expr, expected);
    case EX_CAST:
        return resolve_type(g->c, expr->name, generator_bindings(g), expr->pos);
    case EX_LAMBDA:
        return lambda_type(g, expr->routine);
    case EX_TRY: {
        Type *type = type_at(g->c, hint(g, expr->left, NONE));
        return type && (type->kind == TY_OPTION || type->kind == TY_RESULT) ? type->first : NONE;
    }
    case EX_ARRAY:
        if (descriptor_kind(g, expected) == TY_ARRAY)
            return expected;
        for (Id i = 0; i < expr->arguments.count; ++i) {
            Id element = hint(g, expr->arguments.data[i].value, NONE);
            if (element != NONE)
                return compound(g->c, TY_ARRAY, element, 0);
        }
        return NONE;
    case EX_DICT:
        if (descriptor_kind(g, expected) == TY_DICT)
            return expected;
        if (expr->arguments.count) {
            Id key = hint(g, expr->arguments.data[0].value, NONE);
            Id value = hint(g, expr->arguments.data[1].value, NONE);
            if (key != NONE && value != NONE)
                return compound(g->c, TY_DICT, key, value);
        }
        return NONE;
    case EX_UNARY: {
        Id type = hint(g, expr->left, expected);
        if (expr->op == '-' && (expr->left->kind == EX_INT || expr->left->kind == EX_REAL))
            return type;
        return widen_subrange_type(g, type);
    }
    case EX_BINARY:
        switch (expr->op) {
        case '+': case '-': case '*': case '/': case BIN_DIV: case BIN_MOD: case BIN_SHL: case BIN_SHR:
        case BIN_AND: case BIN_OR: case BIN_XOR: {
            Id left = hint(g, expr->left, expected);
            return widen_subrange_type(g, left != NONE ? left : hint(g, expr->right, expected));
        }
        default:
            return TY_BOOL;
        }
    case EX_IF: {
        Id yes = hint(g, expr->right, expected);
        return yes != NONE ? yes : hint(g, expr->third, expected);
    }
    case EX_WITH:
        return hint(g, expr->left, expected);
    case EX_CASE:
        return selection_hint(g, expr->selection, expected, false);
    default:
        return NONE;
    }
}

Id default_hint(Generator *g, Expr *expr)
{
    Id result = hint(g, expr, NONE);
    if (result != NONE)
        return result;
    switch (expr->kind) {
    case EX_INT:
        return TY_INT;
    case EX_REAL:
        return FPAS_TYPE_FLOAT64;
    case EX_UNARY:
        return widen_subrange_type(g, default_hint(g, expr->left));
    case EX_BINARY:
        return widen_subrange_type(g, arithmetic_type(g, expr, NONE));
    case EX_ARRAY: case EX_DICT:
        if (expr->arguments.count) {
            Id element = default_hint(g, expr->arguments.data[0].value);
            if (element != NONE && expr->kind == EX_ARRAY) {
                for (Id i = 1; i < expr->arguments.count; ++i)
                    if (default_hint(g, expr->arguments.data[i].value) == FPAS_TYPE_FLOAT64)
                        return compound(g->c, TY_ARRAY, FPAS_TYPE_FLOAT64, 0);
                return compound(g->c, TY_ARRAY, element, 0);
            }
            if (element != NONE) {
                Id value = default_hint(g, expr->arguments.data[1].value);
                if (value != NONE)
                    return compound(g->c, TY_DICT, element, value);
            }
        }
        break;
    case EX_IF:
        return default_hint(g, expr->right);
    case EX_CASE:
        return selection_hint(g, expr->selection, NONE, true);
    case EX_TRY: {
        Type *type = type_at(g->c, default_hint(g, expr->left));
        return type && (type->kind == TY_OPTION || type->kind == TY_RESULT) ? type->first : NONE;
    }
    case EX_CALL: {
        Reference ref = reference(g, expr->left);
        if (ref.kind == REF_BUILTIN && ref.id == BI_SOME && expr->arguments.count == 1) {
            Id element = default_hint(g, expr->arguments.data[0].value);
            if (element != NONE)
                return compound(g->c, TY_OPTION, element, 0);
        }
        break;
    }
    }
    return NONE;
}

Id hint(Generator *g, Expr *expr, Id expected)
{
    if (++g->depth > 256)
        fail(g->c, expr->pos, "Expression is too deeply nested");
    Id type = type_hint(g, expr, expected);
    --g->depth;
    return type;
}
