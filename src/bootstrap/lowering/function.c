/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

static void contracts(Generator *g, const Contract *conditions, Id count, Value returned, const char *message)
{
    g->contract = true;
    for (Id i = 0; i < count; ++i) {
        const Contract *clause = &conditions[i];
        ContractUse use = {.fn = g->fn, .pos = clause->condition->pos, .first_code = pc(g),
                           .first_register = g->fn->registers.count};
        Id scope = g->locals.count;
        if (clause->returned != NONE) {
            check_binding_name(g, clause->returned, clause->condition->pos);
            Id written = resolve_type(g->c, clause->result_type, generator_bindings(g), clause->condition->pos);
            if (written != returned.type)
                fail(g->c, clause->condition->pos, "ensures result binding has a different type");
            add_local(g, clause->returned, returned, false, false);
        }
        Value condition = evaluate(g, clause->condition, TY_BOOL);
        if (!g->fn->checking) {
            use.last_code = pc(g);
            use.last_register = g->fn->registers.count;
            PUSH(g->c, g->c->contracts, use);
        }
        g->locals.count = scope;
        Id here = pc(g);
        branch_to(g, condition, NONE, here + 1);
        Value text = load_constant(g, TY_STRING, name_id(g->c, message));
        EMIT(g, RAISE, text.reg, FPAS_CONTRACT_FAILURE, 0, 0);
        patch(g, here, 1, pc(g));
    }
    g->contract = false;
}

void cleanup_to(Generator *g, Id count)
{
    if (g->cleanups > count)
        EMIT(g, CLEANUP_POP, g->cleanups - count, 0, 0, 0);
}

void end_borrows_to(Generator *g, Id count)
{
    for (Id i = g->borrows.count; i > count; --i)
        EMIT(g, END_BORROW, g->borrows.data[i - 1].reg, 0, 0, 0);
}

void return_value(Generator *g, Value value)
{
    end_borrows_to(g, 0);
    cleanup_to(g, 0);
    if (g->fn->ensures.count) {
        /* Result and pattern bindings can occupy several body slots. Other
           branches still need the entire scope after this return. */
        g->hidden.count = 0;
        for (Id i = g->parameters_end; i < g->locals.count; ++i)
            PUSH(g->c, g->hidden, g->locals.data[i]);
        g->locals.count = g->parameters_end;
        contracts(g, g->fn->ensures.data, g->fn->ensures.count, value, "Postcondition failed");
        for (Id i = 0; i < g->hidden.count; ++i)
            PUSH(g->c, g->locals, g->hidden.data[i]);
    }
    if (value.type == TY_VOID)
        EMIT(g, RETURN_VOID, 0, 0, 0, 0);
    else
        EMIT(g, RETURN, value.reg, 0, 0, 0);
}

Value make_closure(Generator *g, Function *fn, Position pos)
{
    Id base = fn->captures.count ? g->fn->registers.count : 0;
    Id count = 0;
    for (Id i = 0; i < fn->captures.count; ++i)
        if (!fn->captures.data[i].unavailable) {
            reg(g, fn->captures.data[i].type, FPAS_ROLE_VALUE);
            ++count;
        }
    Id next = base;
    for (Id i = 0; i < fn->captures.count; ++i) {
        Field capture = fn->captures.data[i];
        if (capture.unavailable)
            continue;
        Id local = g->locals.count;
        while (local > 0 && g->locals.data[local - 1].binding != capture.binding)
            --local;
        if (local == 0)
            fail(g->c, pos, "Cannot capture %s from the current scope", spelling(g->c, capture.name));
        Value value = read_binding(g, (Reference){REF_LOCAL, local - 1, 0}, pos);
        if (value.type != capture.type)
            fail(g->c, pos, "Closure capture has a different type from its definition");
        EMIT(g, COPY, next++, value.reg, 0, 0);
    }
    Value result = slot(g, fn->type);
    EMIT(g, MAKE_CLOSURE, result.reg, fn->index, count ? base : 0, count);
    return result;
}

static void compile_external(Generator *g)
{
    Function *fn = g->fn;
    if (fn->variadic) {
        raise_literal(g, "Variadic C calls require the self-hosted compiler");
        fn->fallthrough = pc(g);
        return;
    }
    Id import = g->c->c_imports.count;
    PUSH(g->c, g->c->c_imports, ((CImport){fn->c_library, fn->c_symbol, fn->type}));
    if (fn->result == TY_VOID) {
        EMIT(g, CALL_C, NONE, import, 0, fn->parameters.count);
        EMIT(g, RETURN_VOID, 0, 0, 0, 0);
    } else {
        Value dest = slot(g, fn->result);
        EMIT(g, CALL_C, dest.reg, import, 0, fn->parameters.count);
        EMIT(g, RETURN, dest.reg, 0, 0, 0);
    }
    /* The return above is the only exit. A zero fallthrough would name the call. */
    fn->fallthrough = pc(g);
}

void compile_routine(Compiler *c, Function *fn)
{
    Generator g = {.c = c, .unit = fn->unit, .fn = fn};
    for (Id j = 0; j < fn->captures.count; ++j) {
        Field capture = fn->captures.data[j];
        Id index = capture.unavailable ? NONE : reg(&g, capture.type, FPAS_ROLE_VALUE);
        add_local(&g, capture.name, (Value){capture.type, index}, false, false);
        g.locals.data[g.locals.count - 1].unavailable = capture.unavailable;
        g.locals.data[g.locals.count - 1].binding = capture.binding;
        g.locals.data[g.locals.count - 1].constant = capture.constant;
        g.locals.data[g.locals.count - 1].graph_input = capture.graph_input;
    }
    Id capture_registers = fn->registers.count;
    for (Id j = 0; j < fn->parameters.count; ++j) {
        Field param = fn->parameters.data[j];
        Id index = reg(&g, param.type, param.borrow || param.resource ? FPAS_ROLE_BORROW : FPAS_ROLE_VALUE);
        add_local(&g, param.name, (Value){param.type, index}, param.borrow, param.borrow);
        g.locals.data[g.locals.count - 1].binding = param.binding;
    }
    g.parameters_end = g.locals.count;
    if (fn->external) {
        compile_external(&g);
        return;
    }
    for (Id j = 0; j < fn->nested.count; ++j)
        check_routine(&g, fn->nested.data[j], fn, NONE);
    contracts(&g, fn->requires.data, fn->requires.count, (Value){TY_VOID, NONE}, "Precondition failed");
    compile_block(&g, fn->body);
    if (fn->result == TY_VOID)
        return_value(&g, (Value){TY_VOID, NONE});
    else {
        fn->fallthrough = pc(&g);
        if (fn->runtime_flags)
            EMIT(&g, RAW_ABORT, 0, 0, 0, 0);
        else
            raise_literal(&g, "Function ended without return");
    }
    if (fn->trim_captures) {
        compact_inputs(&g, fn->captures.count, capture_registers);
        Id retained = 0;
        for (Id i = 0; i < fn->captures.count; ++i)
            if (g.locals.data[i].used)
                fn->captures.data[retained++] = fn->captures.data[i];
        fn->captures.count = retained;
    }
}
