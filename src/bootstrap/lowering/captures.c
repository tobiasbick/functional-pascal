/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#parallel-blocks) */

#include "emit.h"

static void block_names(Compiler *c, bool *names, Block *block);
static void expression_names(Compiler *c, bool *names, Expr *expr, unsigned depth);

static void routine_names(Compiler *c, bool *names, Function *definition)
{
    for (Id i = 0; i < definition->nested.count; ++i)
        routine_names(c, names, definition->nested.data[i]);
    for (Id i = 0; i < definition->requires.count; ++i)
        expression_names(c, names, definition->requires.data[i].condition, 0);
    for (Id i = 0; i < definition->ensures.count; ++i)
        expression_names(c, names, definition->ensures.data[i].condition, 0);
    block_names(c, names, definition->body);
}

static void selection_names(Compiler *c, bool *names, Selection *selection, unsigned depth)
{
    expression_names(c, names, selection->subject, depth);
    expression_names(c, names, selection->otherwise, depth);
    block_names(c, names, selection->default_body);
    for (Id i = 0; i < selection->arms.count; ++i) {
        Arm *arm = &selection->arms.data[i];
        for (Id j = 0; j < arm->patterns.count; ++j)
            expression_names(c, names, arm->patterns.data[j], depth);
        expression_names(c, names, arm->guard, depth);
        expression_names(c, names, arm->value, depth);
        block_names(c, names, arm->body);
    }
}

static void expression_names(Compiler *c, bool *names, Expr *expr, unsigned depth)
{
    if (!expr)
        return;
    if (++depth > 256)
        fail(c, expr->pos, "Expression is too deeply nested");
    if (expr->kind == EX_NAME)
        names[expr->name] = true;
    if (expr->routine)
        routine_names(c, names, expr->routine);
    if (expr->selection)
        selection_names(c, names, expr->selection, depth);
    expression_names(c, names, expr->left, depth);
    expression_names(c, names, expr->right, depth);
    expression_names(c, names, expr->third, depth);
    for (Id i = 0; i < expr->arguments.count; ++i)
        expression_names(c, names, expr->arguments.data[i].value, depth);
}

static void block_names(Compiler *c, bool *names, Block *block)
{
    if (!block)
        return;
    for (Id i = 0; i < block->statements.count; ++i) {
        Statement *stmt = &block->statements.data[i];
        expression_names(c, names, stmt->first, 0);
        expression_names(c, names, stmt->second, 0);
        if (stmt->selection)
            selection_names(c, names, stmt->selection, 0);
        block_names(c, names, stmt->body);
        block_names(c, names, stmt->other);
    }
}

bool *nested_capture_names(Generator *g, Function *definition)
{
    bool *names = allocate(g->c, g->c->strings.count, sizeof(*names));
    routine_names(g->c, names, definition);
    for (Function *outer = g->fn; outer; outer = outer->parent) {
        for (Id i = 0; i < outer->nested.count; ++i) {
            if (!names[outer->nested.data[i]->name])
                continue;
            /* Named routines inherit the complete capture window of their parent. */
            for (Id j = 0; j < outer->captures.count; ++j)
                names[outer->captures.data[j].name] = true;
            break;
        }
    }
    return names;
}
