/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"
#include "diagnostic_codes.h"

static Value read_place(Generator *g, Place *place);

static Place *compile_path(Generator *g, Expr *expr, unsigned depth)
{
    if (depth > 128)
        fail(g->c, expr->pos, "Assignment path is too deeply nested");
    Place *place = allocate(g->c, 1, sizeof(*place));
    place->pos = expr->pos;
    place->root = reference(g, expr);
    if (place->root.kind == REF_LOCAL || place->root.kind == REF_GLOBAL) {
        Id id = place->root.id;
        if (place->root.kind == REF_LOCAL && g->locals.data[id].unavailable)
            fail(g->c, expr->pos, "Closures can only capture immutable value bindings");
        bool mutable = place->root.kind == REF_LOCAL ? g->locals.data[id].mutable : g->c->globals.data[id]->mutable;
        if (!mutable)
            fail(g->c, expr->pos, "Only var bindings can be assigned");
        place->type = reference_type(g, place->root);
        return place;
    }
    if (expr->kind != EX_FIELD && expr->kind != EX_INDEX)
        fail(g->c, expr->pos, "Expected a mutable binding");
    place->parent = compile_path(g, expr->left, depth + 1);
    place->root = place->parent->root;
    place->depth = place->parent->depth + 1;
    if (expr->kind == EX_INDEX) {
        Id parent = place->parent->type;
        if (bit_storage(g->c, parent) != NONE) {
            place->original = read_place(g, place->parent);
            place->bits = allocate(g->c, 1, sizeof(*place->bits));
            *place->bits = compile_bit_selection(g, expr, parent);
            place->type = place->bits->result;
            return place;
        }
        if (expr->third && descriptor_kind(g, parent) == TY_ARRAY)
            fail(g->c, expr->pos, "An array slice is a value, not writable storage");
        if (expr->third)
            fail(g->c, expr->pos, "Only arrays and integers support slices");
        if (parent == TY_BOOL)
            fail(g->c, expr->pos, "A bit value cannot be indexed");
        Id key;
        place->type = indexed_type(g, parent, &key, expr->pos);
        if (parent == TY_STRING)
            fail(g->c, expr->pos, "String elements are immutable");
        place->selector = evaluate(g, expr->right, key).reg;
        place->indexed = true;
    } else {
        Id parent = place->parent->type;
        place->selector = field_index(g, parent, expr->name, expr->pos);
        place->type = type_at(g->c, parent)->fields.data[place->selector].type;
    }
    return place;
}

Place *compile_place(Generator *g, Expr *expr)
{
    return compile_path(g, expr, 0);
}

static Value read_place(Generator *g, Place *place)
{
    if (!place->parent)
        return read_binding(g, place->root, place->pos);
    if (place->bits)
        return read_bits(g, place->original, place->bits);
    Value parent = read_place(g, place->parent);
    Value child = slot(g, place->type);
    instruction(g, place->indexed ? FPAS_OP_GET_INDEX : FPAS_OP_GET_FIELD,
                child.reg, parent.reg, place->selector, 0);
    return child;
}

void assign(Generator *g, Place *place, Value value, Expr *source)
{
    if (place->bits) {
        Value updated = replace_bits(g, place->original, place->bits, value, source);
        assign(g, place->parent, updated, NULL);
    } else if (place->parent) {
        Value parent = read_place(g, place->parent);
        instruction(g, place->indexed ? FPAS_OP_REPLACE_INDEX : FPAS_OP_REPLACE_FIELD,
                    parent.reg, parent.reg, place->selector, value.reg);
        assign(g, place->parent, parent, NULL);
    } else if (place->root.kind == REF_GLOBAL) {
        EMIT(g, GLOBAL_SET, place->root.id, value.reg, 0, 0);
    } else {
        Local local = g->locals.data[place->root.id];
        instruction(g, local.borrow ? FPAS_OP_STORE_BORROW : FPAS_OP_COPY,
                    local.slot.reg, value.reg, 0, 0);
    }
}

static Value path_slot(Generator *g, Place *place)
{
    if (place->bits)
        fail(g->c, place->pos, "Bit selections cannot be passed as var arguments");
    if (place->parent) {
        Value parent = path_slot(g, place->parent);
        Id path = reg(g, place->type, FPAS_ROLE_PLACE);
        instruction(g, place->indexed ? FPAS_OP_INDEX_PLACE : FPAS_OP_FIELD_PLACE,
                    path, parent.reg, place->selector, 0);
        return (Value){place->type, path};
    }
    if (place->root.kind == REF_GLOBAL) {
        Id id = reg(g, place->type, FPAS_ROLE_PLACE);
        EMIT(g, GLOBAL_PLACE, id, place->root.id, 0, 0);
        return (Value){place->type, id};
    }
    Local local = g->locals.data[place->root.id];
    if (local.borrow)
        return local.slot;
    Id id = reg(g, place->type, FPAS_ROLE_PLACE);
    EMIT(g, LOCAL_PLACE, id, local.slot.reg, 0, 0);
    return (Value){place->type, id};
}

static bool same_root(const Place *place, Reference root)
{
    return place && place->root.kind == root.kind && place->root.id == root.id;
}

void check_borrow_read(Generator *g, Reference root, Position pos, Id count)
{
    for (Id i = 0; i < count; ++i) {
        if (same_root(g->borrows.data[i].place, root)) {
            Id name = root.kind == REF_LOCAL ? g->locals.data[root.id].name : g->c->globals.data[root.id]->name;
            fail(g->c, pos, FPAS_DIAG_BORROW_CONFLICT ": Cannot read %s while an earlier var argument borrows it",
                 spelling(g->c, name));
        }
    }
}

/* Either path can end at a prefix of the other. The runtime compares dynamic selectors. */
static bool overlapping(const Place *left, const Place *right)
{
    if (!same_root(left, right->root))
        return false;
    while (left->depth > right->depth)
        left = left->parent;
    while (right->depth > left->depth)
        right = right->parent;
    while (left->parent) {
        if (left->indexed || right->indexed || left->selector != right->selector)
            return false;
        left = left->parent;
        right = right->parent;
    }
    return true;
}

void borrow_place(Generator *g, Place *place, Id destination, Id first)
{
    check_borrow_read(g, place->root, place->pos, first);
    for (Id i = first; i < g->borrows.count; ++i)
        if (overlapping(g->borrows.data[i].place, place))
            fail(g->c, place->pos, FPAS_DIAG_BORROW_CONFLICT ": Statically overlapping exclusive borrows");
    Value path = path_slot(g, place);
    EMIT(g, BORROW, destination, path.reg, FPAS_MODE_VAR, 0);
    PUSH(g->c, g->borrows, ((Borrow){destination, place}));
}
