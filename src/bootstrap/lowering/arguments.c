/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

Id argument_index(Compiler *c, Argument argument, Id position, Field *fields, Id count)
{
    Id index = position;
    if (argument.name != NONE) {
        index = 0;
        while (index < count && fields[index].name != argument.name)
            ++index;
    }
    if (index >= count || argument.borrow != fields[index].borrow)
        fail(c, argument.value->pos, "Invalid argument name, position or mode");
    return index;
}

/* Reserve the runtime argument window first, then evaluate arguments in source order. */
Id compile_arguments(Generator *g, Expr *expr, Field *fields, Id count, Type *record, bool constructing)
{
    Id base = count ? g->fn->registers.count : 0;
    bool *used = allocate(g->c, count, sizeof(*used));
    for (Id i = 0; i < count; ++i) {
        Field field = fields[i];
        uint8_t role = field.borrow || (!constructing && field.resource) ? FPAS_ROLE_BORROW :
                       owned_type(g->c, field.type) ? FPAS_ROLE_OWNER : FPAS_ROLE_VALUE;
        reg(g, field.type, role);
    }
    Id next = 0, first_borrow = g->borrows.count;
    for (Id i = 0; i < expr->arguments.count; ++i) {
        Argument arg = expr->arguments.data[i];
        Id index = argument_index(g->c, arg, next, fields, count);
        if (used[index])
            fail(g->c, arg.value->pos, "Invalid argument name, position or mode");
        if (record && !fields[index].visible && !in_record_unit(g, record->declaration))
            fail(g->c, arg.value->pos, "Private field %s", spelling(g->c, fields[index].name));
        used[index] = true;
        while (next < count && used[next])
            ++next;
        if (arg.borrow) {
            if (g->contract)
                fail(g->c, arg.value->pos, "Contract clauses cannot use var arguments");
            Place *place = compile_place(g, arg.value);
            if (canonical_type(g->c, place->type) != canonical_type(g->c, fields[index].type))
                fail(g->c, arg.value->pos, "var argument type mismatch");
            borrow_place(g, place, base + index, first_borrow);
        } else {
            /* The implicit Self is a receiver. Only explicit arguments can borrow array elements. */
            bool resource = !constructing && fields[index].resource;
            bool indexed_receiver = i == 0 && arg.value->kind == EX_INDEX && expr->left &&
                                    expr->left->kind == EX_FIELD && expr->left->left == arg.value;
            Expr *outer = g->borrow_argument;
            g->borrow_argument = resource && !indexed_receiver ? arg.value : NULL;
            Value value = evaluate(g, arg.value, fields[index].type);
            g->borrow_argument = outer;
            if (resource) {
                if (temporary_owner(g, value)) {
                    EMIT(g, CLEANUP_PUSH, value.reg, 0, 0, 0);
                    ++g->cleanups;
                }
                EMIT(g, BORROW, base + index, value.reg, FPAS_MODE_RESOURCE, 0);
                PUSH(g->c, g->borrows, ((Borrow){base + index, NULL}));
            } else {
                store_window(g, base + index, value, arg.value->pos);
            }
        }
    }
    for (Id i = 0; i < count; ++i) {
        if (used[i])
            continue;
        if (!record || !fields[i].initial)
            fail(g->c, expr->pos, "Missing argument %u", i + 1);
        TypeBindings *bindings = allocate(g->c, 1, sizeof(*bindings));
        *bindings = (TypeBindings){.parameters = record->declaration->parameters,
                                   .arguments = record->arguments};
        Generator init = {.c = g->c, .unit = record->unit, .fn = g->fn, .depth = g->depth,
                          .contract = g->contract, .type_bindings = bindings};
        Value value = evaluate(&init, fields[i].initial, fields[i].type);
        store_window(g, base + i, value, fields[i].initial->pos);
    }
    return base;
}
