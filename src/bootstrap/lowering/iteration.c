/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

#include <string.h>

static Value for_bound(Generator *g, Expr *expr, Id type, bool subrange)
{
    Value bound = evaluate(g, expr, type);
    if (!subrange)
        return bound;
    Value base = slot(g, TY_INT);
    EMIT(g, CONVERT, base.reg, bound.reg, 0, 0);
    return base;
}

static void iteration_body(Generator *g, Statement *stmt, Value item, Loop *loop)
{
    Id scope = g->locals.count;
    g->loop = loop;
    add_local(g, stmt->name, item, false, false);
    compile_block(g, stmt->body);
    g->locals.count = scope;
    g->loop = loop->parent;
    patch_list(g, &loop->continues, 0);
}

static const char *collection_unit(Generator *g, Id described)
{
    Type *type = type_at(g->c, described);
    if (!type || type->kind != TY_RECORD || !type->declaration ||
        type->declaration->unit->import_name == NONE)
        return "";
    return spelling(g->c, type->declaration->unit->import_name);
}

static Function *cursor_method(Generator *g, TypeDeclaration *decl, Id owner, const char *name, bool instance,
                               Position pos)
{
    Function *method = find_method(decl, name_id(g->c, name), instance);
    if (!method || !method->visible)
        fail(g->c, pos, "Missing standard iteration method %s", name);
    /* These methods have no routine type parameters. The owner supplies all bindings. */
    Expr call = {.pos = pos};
    Function *fn = specialize(g, method, &call, NULL, owner, NONE, false, false);
    if (fn->parameters.count != 1 || fn->parameters.data[0].type != owner ||
        fn->parameters.data[0].borrow == instance)
        fail(g->c, pos, "Wrong signature for standard iteration method %s", name);
    return fn;
}

/* Return Std.Collections.Iterators.Iterable, or NULL when no loaded unit declares it. */
static TypeDeclaration *standard_iterable(Generator *g)
{
    for (Id i = 0; i < g->c->declarations.count; ++i) {
        TypeDeclaration *decl = g->c->declarations.data[i];
        if (decl->shape.kind == TY_CONSTRAINT && decl->unit->import_name != NONE &&
            strcmp(spelling(g->c, decl->name), "Iterable") == 0 &&
            strcmp(spelling(g->c, decl->unit->import_name), "Std.Collections.Iterators") == 0)
            return decl;
    }
    return NULL;
}

static void cursor_loop(Generator *g, Statement *stmt, Value source, Id declared)
{
    const char cursor_unit[] = "Std.Collections.Iterators";
    TypeDeclaration *iterable = standard_iterable(g);
    if (!iterable || declared_constraint(g->c, source.type, iterable) == NONE)
        fail(g->c, stmt->pos, "for in needs an array, dictionary, string, or Iterable value");
    Type *type = type_at(g->c, source.type);
    TypeDeclaration *owner = type->kind == TY_PARAMETER ? iterable : type->declaration;
    Function *iterate = cursor_method(g, owner, source.type, "Iterate", true, stmt->pos);
    if (strcmp(collection_unit(g, iterate->result), cursor_unit) != 0)
        fail(g->c, stmt->pos, "Iterate must return a standard cursor");
    Value cursor = slot(g, iterate->result);
    EMIT(g, CALL, cursor.reg, iterate->index, source.reg, 1);

    Function *next = cursor_method(g, type_at(g->c, cursor.type)->declaration, cursor.type, "Next", false,
                                   stmt->pos);
    Type *result = type_at(g->c, next->result);
    if (!result || result->kind != TY_OPTION)
        fail(g->c, stmt->pos, "Next must return an option");
    Id element = result->first;
    if (declared != NONE && declared != element)
        fail(g->c, stmt->pos, "Iteration item type mismatch");
    if (owned_type(g->c, element))
        fail(g->c, stmt->pos, "for in cannot copy owned elements from a collection");

    Value some = load_constant(g, TY_INT, 1);
    uint32_t top = pc(g);
    Id place = reg(g, cursor.type, FPAS_ROLE_PLACE);
    Id borrow = reg(g, cursor.type, FPAS_ROLE_BORROW);
    EMIT(g, LOCAL_PLACE, place, cursor.reg, 0, 0);
    EMIT(g, BORROW, borrow, place, FPAS_MODE_VAR, 0);
    Value option = slot(g, next->result);
    EMIT(g, CALL, option.reg, next->index, borrow, 1);
    EMIT(g, END_BORROW, borrow, 0, 0, 0);
    Value tag = slot(g, TY_INT);
    Value compare = slot(g, TY_BOOL);
    EMIT(g, GET_TAG, tag.reg, option.reg, 0, 0);
    EMIT(g, COMPARE, compare.reg, tag.reg, some.reg, 0);
    uint32_t branch = pc(g);
    branch_to(g, compare, branch + 1, NONE);
    Value item = extract_field(g, option, 0, element, stmt->pos);
    Loop loop = {.parent = g->loop, .cleanups = g->cleanups};
    iteration_body(g, stmt, item, &loop);
    jump_to(g, top);
    patch(g, branch, 2, pc(g));
    patch_list(g, &loop.breaks, 0);
}

void compile_iteration(Generator *g, Statement *stmt)
{
    Value counter = {0}, limit = {0}, collection = {0};
    bool each = stmt->kind == ST_EACH;
    Id element;
    Id declared = resolve_type(g->c, stmt->type, generator_bindings(g), stmt->pos);
    bool subrange = !each && descriptor_kind(g, declared) == TY_SUBRANGE;
    uint16_t read = FPAS_OP_GET_INDEX;
    if (each) {
        Expr *source = stmt->first;
        bool sliced = source->kind == EX_INDEX && source->third;
        collection = evaluate(g, sliced ? source->left : source, NONE);
        if (sliced)
            array_bounds(g, source, collection, &counter, &limit);
        else if (owned_type(g->c, collection.type))
            fail(g->c, source->pos, "for in cannot copy owned elements from a collection");
        Type *type = type_at(g->c, collection.type);
        if (type && (type->kind == TY_RECORD || type->kind == TY_PARAMETER)) {
            cursor_loop(g, stmt, collection, declared);
            return;
        }
        if (type && type->kind == TY_DICT) {
            element = type->first;
            read = FPAS_OP_DICT_KEY_AT;
        } else {
            Id key;
            element = indexed_type(g, collection.type, &key, stmt->pos);
        }
        if (declared != NONE && declared != element)
            fail(g->c, stmt->pos, "Iteration item type mismatch");
        if (!sliced) {
            counter = load_constant(g, TY_INT, 0);
            limit = slot(g, TY_INT);
            EMIT(g, LENGTH, limit.reg, collection.reg, 0, 0);
        }
    } else {
        if (declared == NONE)
            fail(g->c, stmt->pos, "A counted for needs an explicit counter type");
        if (!subrange && (declared < FPAS_TYPE_INT8 || declared > FPAS_TYPE_UINT128))
            fail(g->c, stmt->pos, "A counted for needs an integer or subrange counter");
        element = declared;
        counter = for_bound(g, stmt->first, element, subrange);
        limit = for_bound(g, stmt->second, element, subrange);
    }

    Value step = load_constant(g, counter.type, 1);
    Value compare = slot(g, TY_BOOL);
    uint32_t top = pc(g);
    EMIT(g, COMPARE, compare.reg, counter.reg, limit.reg, each ? 2 : stmt->descending ? 5 : 3);
    uint32_t branch = pc(g);
    branch_to(g, compare, branch + 1, NONE);
    Value item = counter;
    if (each) {
        item = slot(g, element);
        instruction(g, read, item.reg, collection.reg, counter.reg, 0);
    } else if (subrange) {
        item = slot(g, element);
        EMIT(g, CONVERT, item.reg, counter.reg, 0, 0);
    }

    Loop loop = {.parent = g->loop, .cleanups = g->cleanups};
    iteration_body(g, stmt, item, &loop);
    uint32_t last = NONE;
    if (!each) {
        /* Exit before stepping past the final value, including at a type limit. */
        EMIT(g, COMPARE, compare.reg, counter.reg, limit.reg, 0);
        last = pc(g);
        branch_to(g, compare, NONE, last + 1);
    }
    instruction(g, stmt->descending ? FPAS_OP_SUB : FPAS_OP_ADD, counter.reg, counter.reg, step.reg, 0);
    jump_to(g, top);
    patch(g, branch, 2, pc(g));
    if (last != NONE)
        patch(g, last, 1, pc(g));
    patch_list(g, &loop.breaks, 0);
}
