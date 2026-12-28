/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#parallel-blocks) */

#include "emit.h"

static void block_names(Compiler *c, uint32_t *names, uint32_t mark, Block *block);
static void expression_names(Compiler *c, uint32_t *names, uint32_t mark, Expr *expr, unsigned depth);

static void routine_names(Compiler *c, uint32_t *names, uint32_t mark, Function *definition)
{
    for (Id i = 0; i < definition->nested.count; ++i)
        routine_names(c, names, mark, definition->nested.data[i]);
    for (Id i = 0; i < definition->requires.count; ++i)
        expression_names(c, names, mark, definition->requires.data[i].condition, 0);
    for (Id i = 0; i < definition->ensures.count; ++i)
        expression_names(c, names, mark, definition->ensures.data[i].condition, 0);
    block_names(c, names, mark, definition->body);
}

static void selection_names(Compiler *c, uint32_t *names, uint32_t mark, Selection *selection, unsigned depth)
{
    expression_names(c, names, mark, selection->subject, depth);
    expression_names(c, names, mark, selection->otherwise, depth);
    block_names(c, names, mark, selection->default_body);
    for (Id i = 0; i < selection->arms.count; ++i) {
        Arm *arm = &selection->arms.data[i];
        for (Id j = 0; j < arm->patterns.count; ++j)
            expression_names(c, names, mark, arm->patterns.data[j], depth);
        expression_names(c, names, mark, arm->guard, depth);
        expression_names(c, names, mark, arm->value, depth);
        block_names(c, names, mark, arm->body);
    }
}

static void expression_names(Compiler *c, uint32_t *names, uint32_t mark, Expr *expr, unsigned depth)
{
    if (!expr)
        return;
    if (++depth > 256)
        fail(c, expr->pos, "Expression is too deeply nested");
    if (expr->kind == EX_NAME)
        names[expr->name] = mark;
    if (expr->routine)
        routine_names(c, names, mark, expr->routine);
    if (expr->selection)
        selection_names(c, names, mark, expr->selection, depth);
    expression_names(c, names, mark, expr->left, depth);
    expression_names(c, names, mark, expr->right, depth);
    expression_names(c, names, mark, expr->third, depth);
    for (Id i = 0; i < expr->arguments.count; ++i)
        expression_names(c, names, mark, expr->arguments.data[i].value, depth);
}

static void block_names(Compiler *c, uint32_t *names, uint32_t mark, Block *block)
{
    if (!block)
        return;
    for (Id i = 0; i < block->statements.count; ++i) {
        Statement *stmt = &block->statements.data[i];
        expression_names(c, names, mark, stmt->first, 0);
        expression_names(c, names, mark, stmt->second, 0);
        if (stmt->selection)
            selection_names(c, names, mark, stmt->selection, 0);
        block_names(c, names, mark, stmt->body);
        block_names(c, names, mark, stmt->other);
    }
}

uint32_t *nested_capture_names(Generator *g, Function *definition, uint32_t *generation)
{
    uint32_t *names = acquire_name_marks(g->c, generation);
    uint32_t mark = *generation;
    routine_names(g->c, names, mark, definition);
    for (Function *outer = g->fn; outer; outer = outer->parent) {
        for (Id i = 0; i < outer->nested.count; ++i) {
            if (names[outer->nested.data[i]->name] != mark)
                continue;
            /* Named routines inherit the complete capture window of their parent. */
            for (Id j = 0; j < outer->captures.count; ++j)
                names[outer->captures.data[j].name] = mark;
            break;
        }
    }
    return names;
}
