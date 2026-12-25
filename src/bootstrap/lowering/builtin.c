/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

Id builtin_type(Generator *g, Id bi, Id receiver_type, Id expected)
{
    switch (bi) {
    case BI_ARGUMENTS: return g->c->strings_type;
    case BI_READ_BYTES: return g->c->read_result;
    case BI_RESOLVE_PATH: return g->c->path_result;
    case BI_LIST_DIRECTORY: return g->c->list_result;
    case BI_WRITE_BYTES: return g->c->write_result;
    case BI_UTF8: return g->c->bytes;
    case BI_LENGTH: return TY_INT;
    case BI_IS_OK: return TY_BOOL;
    case BI_CHR: case BI_PLATFORM: return TY_STRING;
    case BI_UNWRAP: {
        Type *sum = type_at(g->c, receiver_type);
        return sum && (sum->kind == TY_OPTION || sum->kind == TY_RESULT) ? sum->first : NONE;
    }
    case BI_SOME: case BI_NONE: case BI_OK: case BI_ERROR:
        return expected;
    }
    return TY_VOID;
}

static Value success_tag(Generator *g, Value value, bool option)
{
    Value tag = slot(g, TY_INT);
    EMIT(g, GET_TAG, tag.reg, value.reg, 0, 0);
    Value ok = load_constant(g, TY_INT, option ? 1 : 0);
    Value test = slot(g, TY_BOOL);
    EMIT(g, COMPARE, test.reg, tag.reg, ok.reg, 0);
    return test;
}

static Value unwrap(Generator *g, Expr *expr, Value value)
{
    Type *sum = type_at(g->c, value.type);
    if (!sum || (sum->kind != TY_OPTION && sum->kind != TY_RESULT))
        fail(g->c, expr->pos, "Unwrap needs an option or result");
    bool option = sum->kind == TY_OPTION;
    Value test = success_tag(g, value, option);
    uint32_t at = pc(g);
    branch_to(g, test, NONE, at + 1);
    if (temporary_owner(g, value))
        EMIT(g, DROP_OWNER, value.reg, 0, 0, 0);
    raise_literal(g, option ? "Cannot unwrap None" : "Unwrap of an empty option or failed result");
    patch(g, at, 1, pc(g));
    return extract_field(g, value, 0, sum->first, expr->pos);
}

Id code_point_signature(Compiler *c)
{
    Field parameter = {.name = name_id(c, "Code"), .type = TY_INT};
    Function fn = {.result = TY_STRING, .parameters = {&parameter, 1, 1}};
    return signature(c, &fn);
}

Value evaluate_builtin(Generator *g, Expr *expr, Id bi, Expr *receiver, Id receiver_type, Id expected)
{
    if (g->contract && (bi == BI_READ_BYTES || bi == BI_WRITE_BYTES || bi == BI_RESOLVE_PATH ||
                        bi == BI_LIST_DIRECTORY))
        fail(g->c, expr->pos, "Contract clauses cannot perform host I/O");
    if (bi >= BI_SOME)
        return construct_variant(g, expr, (Reference){REF_BUILTIN, bi, 0}, expected);
    Id count = bi == BI_ARGUMENTS || bi == BI_PLATFORM || receiver ? 0 :
               bi == BI_WRITE_BYTES || bi == BI_RESOLVE_PATH ? 2 : 1;
    if (expr->arguments.count != count)
        fail(g->c, expr->pos, "Wrong number of intrinsic arguments");
    Id result_type = builtin_type(g, bi, receiver_type, expected);
    if (bi == BI_RESOLVE_PATH || bi == BI_LIST_DIRECTORY) {
        Field fields[] = {{.name = name_id(g->c, "Path"), .type = TY_STRING},
                          {.name = name_id(g->c, "Follow"), .type = TY_BOOL}};
        Id base = compile_arguments(g, expr, fields, count, NULL, false);
        Value result = slot(g, result_type);
        EMIT(g, HOST_CALL, result.reg,
             bi == BI_RESOLVE_PATH ? IMPORT_RESOLVE_PATH : IMPORT_LIST_DIRECTORY, base, count);
        return result;
    }
    if (bi == BI_READ_BYTES || bi == BI_WRITE_BYTES) {
        Field fields[] = {{.name = name_id(g->c, "Path"), .type = TY_STRING},
                          {.name = name_id(g->c, "Data"), .type = g->c->bytes}};
        Id base = g->fn->registers.count;
        /* Reserve the write mode next to the explicit argument registers. */
        if (bi == BI_WRITE_BYTES) {
            reg(g, TY_STRING, FPAS_ROLE_VALUE);
            reg(g, g->c->bytes, FPAS_ROLE_VALUE);
            reg(g, TY_UINT, FPAS_ROLE_VALUE);
        }
        Id values = compile_arguments(g, expr, fields, count, NULL, false);
        if (bi == BI_WRITE_BYTES) {
            EMIT(g, COPY, base, values, 0, 0);
            EMIT(g, COPY, base + 1, values + 1, 0, 0);
            Value mode = load_constant(g, TY_UINT, 0);
            EMIT(g, COPY, base + 2, mode.reg, 0, 0);
        }
        Value result = slot(g, result_type);
        EMIT(g, HOST_CALL, result.reg, bi == BI_READ_BYTES ? IMPORT_READ : IMPORT_WRITE,
             base, bi == BI_WRITE_BYTES ? 3 : 1);
        return result;
    }
    for (Id i = 0; i < count; ++i)
        if (expr->arguments.data[i].borrow || (expr->arguments.data[i].name != NONE &&
            (bi != BI_CHR || expr->arguments.data[i].name != name_id(g->c, "Code"))))
            fail(g->c, expr->arguments.data[i].value->pos, "Unknown intrinsic argument label or mode");
    if (bi == BI_ARGUMENTS || bi == BI_PLATFORM) {
        Value result = slot(g, result_type);
        uint16_t operation = bi == BI_ARGUMENTS ? FPAS_OP_ARGUMENTS : FPAS_OP_PLATFORM;
        instruction(g, operation, result.reg, 0, 0, 0);
        return result;
    }
    Id type = bi == BI_CHR ? TY_INT : (bi == BI_UTF8 || bi == BI_PANIC ? TY_STRING : NONE);
    Id borrows = g->borrows.count;
    Value input = receiver ? evaluate_receiver(g, receiver, type) : evaluate(g, expr->arguments.data[0].value, type);
    Value result;
    if (bi == BI_UNWRAP) {
        result = unwrap(g, expr, input);
    } else if (bi == BI_IS_OK) {
        if (descriptor_kind(g, input.type) != TY_RESULT)
            fail(g->c, expr->pos, "IsOk needs a result");
        result = success_tag(g, input, false);
    } else if (bi == BI_PANIC) {
        EMIT(g, RAISE, input.reg, FPAS_PANIC, 0, 0);
        return (Value){TY_VOID, NONE};
    } else {
        if (bi == BI_LENGTH && input.type != TY_STRING &&
            descriptor_kind(g, input.type) != TY_ARRAY && descriptor_kind(g, input.type) != TY_DICT)
            fail(g->c, expr->pos, "Length needs a string, array or dictionary");
        result = slot(g, result_type);
        uint16_t op = bi == BI_CHR ? FPAS_OP_STRING_CHR : bi == BI_UTF8 ? FPAS_OP_STRING_UTF8_BYTES : FPAS_OP_LENGTH;
        instruction(g, op, result.reg, input.reg, 0, 0);
    }
    finish_read(g, input, borrows);
    return result;
}
