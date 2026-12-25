/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

static void compile_statement(Generator *g, Statement *stmt);

void compile_block(Generator *g, Block *block)
{
    if (!block)
        return;
    Id scope = g->locals.count;
    Id cleanups = g->cleanups;
    for (Id i = 0; i < block->statements.count; ++i)
        compile_statement(g, &block->statements.data[i]);
    g->locals.count = scope;
    cleanup_to(g, cleanups);
    g->cleanups = cleanups;
}

static void if_statement(Generator *g, Statement *stmt)
{
    Value test = evaluate(g, stmt->first, TY_BOOL);
    uint32_t branch = pc(g);
    branch_to(g, test, branch + 1, NONE);
    compile_block(g, stmt->body);
    if (!stmt->other) {
        patch(g, branch, 2, pc(g));
        return;
    }
    uint32_t done = pc(g);
    jump_to(g, NONE);
    patch(g, branch, 2, pc(g));
    compile_block(g, stmt->other);
    patch(g, done, 0, pc(g));
}

static void conditional_loop(Generator *g, Statement *stmt)
{
    Loop loop = {.parent = g->loop, .cleanups = g->cleanups};
    g->loop = &loop;
    uint32_t top = pc(g);
    uint32_t branch;
    if (stmt->kind == ST_REPEAT) {
        compile_block(g, stmt->body);
        patch_list(g, &loop.continues, 0);
        Value condition = evaluate(g, stmt->first, TY_BOOL);
        branch = pc(g);
        branch_to(g, condition, NONE, top);
        patch(g, branch, 1, pc(g));
    } else {
        Value condition = evaluate(g, stmt->first, TY_BOOL);
        branch = pc(g);
        branch_to(g, condition, branch + 1, NONE);
        compile_block(g, stmt->body);
        patch_list(g, &loop.continues, 0);
        jump_to(g, top);
        patch(g, branch, 2, pc(g));
    }
    patch_list(g, &loop.breaks, 0);
    g->loop = loop.parent;
}

static void compile_statement(Generator *g, Statement *stmt)
{
    switch (stmt->kind) {
    case ST_BLOCK:
        compile_block(g, stmt->body);
        break;
    case ST_PARALLEL:
        compile_parallel(g, stmt->body, stmt->cpu_percent);
        break;
    case ST_VAR: case ST_CONST: case ST_USING: {
        check_binding_name(g, stmt->name, stmt->pos);
        Id type = resolve_type(g->c, stmt->type, generator_bindings(g), stmt->pos);
        Value storage = evaluate(g, stmt->first, type);
        if (storage.type == TY_VOID)
            fail(g->c, stmt->pos, "Binding needs a value");
        if (stmt->kind == ST_USING) {
            if (g->fn->checking && symbolic_type(storage.type)) {
                add_local(g, stmt->name, storage, false, false);
                break;
            }
            if (!temporary_owner(g, storage))
                fail(g->c, stmt->pos, "A using const binding needs a fresh resource");
            EMIT(g, CLEANUP_PUSH, storage.reg, 0, 0, 0);
            ++g->cleanups;
        } else if (owned_type(g->c, storage.type)) {
            fail(g->c, stmt->pos, "A resource requires a using const binding");
        }
        add_local(g, stmt->name, storage, stmt->kind == ST_VAR, false);
        if (stmt->kind == ST_CONST)
            remember_pattern_constant(g, stmt->first);
        break;
    }
    case ST_ASSIGN: {
        Place *place = compile_place(g, stmt->first);
        Value value = evaluate(g, stmt->second, place->type);
        assign(g, place, value, stmt->second);
        break;
    }
    case ST_RETURN:
        if (stmt->first && g->fn->result != TY_VOID) {
            Value result = evaluate(g, stmt->first, g->fn->result);
            if (owned_type(g->c, result.type) && !temporary_owner(g, result))
                fail(g->c, stmt->pos, "Cannot return a scoped or borrowed resource");
            return_value(g, result);
        } else if (!stmt->first && g->fn->result == TY_VOID) {
            return_value(g, (Value){TY_VOID, NONE});
        } else {
            fail(g->c, stmt->pos, "Return must match the routine result type");
        }
        break;
    case ST_CALL: case ST_DISCARD: {
        Value item = evaluate(g, stmt->first, NONE);
        check_statement_result(g->c, stmt, item.type);
        if (temporary_owner(g, item))
            EMIT(g, DROP_OWNER, item.reg, 0, 0, 0);
        break;
    }
    case ST_IF:
        if_statement(g, stmt);
        break;
    case ST_WHILE: case ST_REPEAT:
        conditional_loop(g, stmt);
        break;
    case ST_EACH: case ST_FOR:
        check_binding_name(g, stmt->name, stmt->pos);
        compile_iteration(g, stmt);
        break;
    case ST_CASE:
        (void)compile_selection(g, stmt->selection, NONE, false, stmt->pos);
        break;
    case ST_BREAK: case ST_CONTINUE: {
        if (!g->loop)
            fail(g->c, stmt->pos, "Loop control outside a loop");
        Jumps *jumps = stmt->kind == ST_BREAK ? &g->loop->breaks : &g->loop->continues;
        cleanup_to(g, g->loop->cleanups);
        PUSH(g->c, *jumps, pc(g));
        jump_to(g, NONE);
        break;
    }
    case ST_NULL:
        break;
    }
}
