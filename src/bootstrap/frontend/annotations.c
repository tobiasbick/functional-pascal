/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

#include <stdio.h>
#include <string.h>

enum {
    ANN_TYPE = 1u, ANN_FIELD = 2u, ANN_METHOD = 4u, ANN_ROUTINE = 8u,
    RETENTION_SOURCE = 1u, RETENTION_RUNTIME = 2u
};

typedef AnnotationMark Mark;

typedef struct {
    unsigned retention, targets;
    bool repeatable, binds, present;
} Policy;

static bool reflection_leaf(const Parser *p, const Expr *expr, const char **leaf)
{
    if (!expr || expr->kind != EX_FIELD || !expr->left || expr->left->kind != EX_NAME)
        return false;
    const Import *import = find_import(p->unit, expr->left->name);
    if (!import || strcmp(spelling(p->c, import->unit_name), "Std.Reflection") != 0)
        return false;
    *leaf = spelling(p->c, expr->name);
    return true;
}

static const char *policy_name(const Parser *p, const Expr *expr)
{
    const char *leaf = NULL;
    if (!reflection_leaf(p, expr, &leaf))
        return NULL;
    if (strcmp(leaf, "Retention") == 0 || strcmp(leaf, "Target") == 0 ||
        strcmp(leaf, "Repeatable") == 0 || strcmp(leaf, "BindArguments") == 0)
        return leaf;
    return NULL;
}

static const char *enum_leaf(const Parser *p, const Expr *expr, const char *family)
{
    if (!expr || expr->kind != EX_FIELD || !expr->left || expr->left->kind != EX_FIELD)
        return NULL;
    if (!expr->left->left || expr->left->left->kind != EX_NAME)
        return NULL;
    if (strcmp(spelling(p->c, expr->left->name), family) != 0)
        return NULL;
    const Import *import = find_import(p->unit, expr->left->left->name);
    if (!import || strcmp(spelling(p->c, import->unit_name), "Std.Reflection") != 0)
        return NULL;
    return spelling(p->c, expr->name);
}

static unsigned target_bit(const char *name)
{
    if (strcmp(name, "TypeDeclaration") == 0) return ANN_TYPE;
    if (strcmp(name, "Field") == 0) return ANN_FIELD;
    if (strcmp(name, "Method") == 0) return ANN_METHOD;
    if (strcmp(name, "Routine") == 0) return ANN_ROUTINE;
    return 0;
}

static void read_targets(Parser *p, Policy *policy, const Expr *list)
{
    if (list->kind != EX_ARRAY)
        fail(p->c, list->pos, "Expected [");
    for (Id i = 0; i < list->arguments.count; ++i) {
        const Expr *item = list->arguments.data[i].value;
        const char *selected = enum_leaf(p, item, "ElementType");
        unsigned bit = selected ? target_bit(selected) : 0;
        if (bit == 0)
            fail(p->c, item->pos, "Unknown annotation target");
        if (policy->targets & bit)
            fail(p->c, item->pos, "Duplicate annotation target");
        policy->targets |= bit;
    }
}

static void read_policy(Parser *p, Policy *policy, const Mark *mark, const char *leaf)
{
    if (strcmp(leaf, "Repeatable") == 0 && !policy->repeatable) {
        policy->repeatable = true;
        return;
    }
    if (strcmp(leaf, "BindArguments") == 0 && !policy->binds) {
        policy->binds = true;
        return;
    }
    if (strcmp(leaf, "Retention") == 0 && policy->retention == 0 && mark->arguments.count > 0) {
        Expr *arg = mark->arguments.data[0].value;
        const char *selected = enum_leaf(p, arg, "RetentionPolicy");
        if (selected && strcmp(selected, "Runtime") == 0)
            policy->retention = RETENTION_RUNTIME;
        else if (selected && strcmp(selected, "Source") == 0)
            policy->retention = RETENTION_SOURCE;
        else
            fail(p->c, arg->pos, "Unknown annotation retention policy");
        return;
    }
    if (strcmp(leaf, "Target") == 0 && policy->targets == 0 && mark->arguments.count > 0) {
        read_targets(p, policy, mark->arguments.data[0].value);
        return;
    }
    fail(p->c, mark->pos, "Unknown or duplicate annotation policy");
}

static void absorb_policies(Parser *p, AnnotationList *list, TypeDeclaration *decl)
{
    if (!list)
        return;
    Policy policy = {0};
    for (Id i = 0; i < list->items.count; ++i) {
        const char *leaf = policy_name(p, list->items.data[i].name);
        if (!leaf)
            continue;
        read_policy(p, &policy, &list->items.data[i], leaf);
        policy.present = true;
    }
    if (decl && decl->annotation) {
        decl->retention = policy.retention;
        decl->targets = policy.targets;
        decl->repeatable = policy.repeatable;
        decl->binds = policy.binds;
        if (policy.binds && (policy.retention != RETENTION_RUNTIME || policy.targets != ANN_ROUTINE ||
                             decl->shape.fields.count != 0))
            fail(p->c, decl->pos, "BindArguments requires a runtime routine annotation without elements");
    } else if (policy.present) {
        fail(p->c, list->pos, "Reflection policies require an annotation declaration");
    }
}

static Id joined(Compiler *c, Id prefix, Id suffix)
{
    const char *left = spelling(c, prefix);
    const char *right = spelling(c, suffix);
    size_t left_count = strlen(left), right_count = strlen(right);
    char *text = allocate(c, left_count + right_count + 2, 1);
    memcpy(text, left, left_count);
    text[left_count] = '.';
    memcpy(text + left_count + 1, right, right_count + 1);
    return name_id(c, text);
}

static Id annotation_key(Parser *p, const Expr *expr)
{
    if (expr->kind == EX_NAME) {
        if (p->unit->import_name != NONE)
            return joined(p->c, p->unit->import_name, expr->name);
        return expr->name;
    }
    if (expr->kind == EX_FIELD && expr->left && expr->left->kind == EX_NAME) {
        const Import *import = find_import(p->unit, expr->left->name);
        return joined(p->c, import ? import->unit_name : expr->left->name, expr->name);
    }
    return expr->name;
}

static TypeDeclaration *lookup_annotation(Parser *p, const Expr *expr)
{
    if (expr->kind == EX_NAME)
        return find_type_declaration(p->c, p->unit, expr->name);
    if (expr->kind != EX_FIELD || !expr->left || expr->left->kind != EX_NAME)
        return NULL;
    const Import *import = find_import(p->unit, expr->left->name);
    if (!import || import->kind != UNIT_USER || !import->unit)
        return NULL;
    TypeDeclaration *decl = find_type_declaration(p->c, import->unit, expr->name);
    if (decl && !decl->visible)
        fail(p->c, expr->pos, "Type %s is not public", spelling(p->c, expr->name));
    return decl;
}

static Id field_index(const Type *type, Id name)
{
    for (Id i = 0; i < type->fields.count; ++i)
        if (type->fields.data[i].name == name)
            return i;
    return NONE;
}

static void check_elements(Parser *p, const Mark *mark, const TypeDeclaration *decl)
{
    const Type *type = &decl->shape;
    Id first = type->fields.count ? type->fields.data[0].name : NONE;
    VECTOR(Id) seen = {0};
    for (Id i = 0; i < mark->arguments.count; ++i) {
        Argument arg = mark->arguments.data[i];
        bool named = arg.name != NONE;
        if (!named && seen.count > 0)
            fail(p->c, arg.value->pos, "The annotation shorthand takes one argument");
        Id element = named ? arg.name : first;
        Id index = element == NONE ? NONE : field_index(type, element);
        if (index == NONE)
            fail(p->c, arg.value->pos, "Unknown annotation element %s",
                 element == NONE ? "" : spelling(p->c, element));
        for (Id j = 0; j < seen.count; ++j)
            if (seen.data[j] == element)
                fail(p->c, arg.value->pos, "Duplicate annotation argument %s", spelling(p->c, element));
        PUSH(p->c, seen, element);
        check_annotation_literal(p, arg.value, type->fields.data[index].type);
        if (!named && i + 1 < mark->arguments.count)
            fail(p->c, arg.value->pos, "The annotation shorthand takes one argument");
    }
    for (Id i = 0; i < type->fields.count; ++i) {
        Field field = type->fields.data[i];
        bool found = false;
        for (Id j = 0; j < seen.count; ++j)
            found = found || seen.data[j] == field.name;
        if (!found && !field.initial)
            fail(p->c, mark->pos, "Missing annotation element %s", spelling(p->c, field.name));
    }
}

static void bind_call(Parser *p, Function *fn, Mark *mark)
{
    if (!fn || fn->result != TY_VOID)
        fail(p->c, mark->pos, "BindArguments requires a procedure");
    for (Id i = 0; i < fn->parameters.count; ++i)
        if (fn->parameters.data[i].borrow)
            fail(p->c, mark->pos, "BindArguments requires value parameters");
    Compiler *c = p->c;
    Expr *callee = expr_node(p, EX_NAME);
    callee->pos = mark->pos;
    callee->name = fn->name;
    Expr *call = expr_node(p, EX_CALL);
    call->pos = mark->pos;
    call->left = callee;
    call->arguments.data = mark->arguments.data;
    call->arguments.count = mark->arguments.count;
    call->arguments.capacity = mark->arguments.capacity;
    Block *body = allocate(c, 1, sizeof(*body));
    Statement stmt = {.kind = ST_CALL, .pos = mark->pos, .first = call};
    PUSH(c, body->statements, stmt);
    char label[64];
    snprintf(label, sizeof label, "$annotation.%zu", mark->pos.offset);
    Function *wrapper = allocate(c, 1, sizeof(*wrapper));
    *wrapper = (Function){.unit = fn->unit, .pos = mark->pos, .name = name_id(c, label),
                          .body = body, .result = TY_VOID};
    wrapper->index = c->routine_symbols.count;
    PUSH(c, c->routine_symbols, wrapper);
    PUSH(c, c->routines, wrapper);
    mark->wrapper = wrapper;
}

static void check_applied(Parser *p, AnnotationList *list, unsigned site, Function *fn, bool visible)
{
    if (!list)
        return;
    VECTOR(TypeDeclaration *) seen = {0};
    for (Id i = 0; i < list->items.count; ++i) {
        Mark *mark = &list->items.data[i];
        if (policy_name(p, mark->name))
            continue;
        if (runtime_annotation(p, mark->name)) {
            if (site != ANN_ROUTINE || !fn || !fn->runtime_flags)
                fail(p->c, mark->pos, "Runtime annotations require a top-level routine");
            continue;
        }
        Id key = annotation_key(p, mark->name);
        TypeDeclaration *decl = lookup_annotation(p, mark->name);
        if (!decl)
            fail(p->c, mark->pos, "Unknown annotation %s", spelling(p->c, key));
        if (!decl->annotation)
            fail(p->c, mark->pos, "Expected an annotation type");
        bool duplicate = false;
        for (Id j = 0; j < seen.count; ++j)
            duplicate = duplicate || seen.data[j] == decl;
        if (duplicate && !decl->repeatable)
            fail(p->c, mark->pos, "Duplicate annotation %s", spelling(p->c, key));
        else if (decl->targets != 0 && (decl->targets & site) == 0)
            fail(p->c, mark->pos, "Annotation is not allowed on this declaration");
        else if (decl->binds)
            bind_call(p, fn, mark);
        else
            check_elements(p, mark, decl);
        if (visible && decl->retention == RETENTION_RUNTIME) {
            mark->retained = decl;
            if (list->site == 0) {
                PUSH(p->c, p->c->annotation_sites, list);
                list->site = p->c->annotation_sites.count;
            }
        }
        PUSH(p->c, seen, decl);
    }
}

static void absorb_declaration(Parser *p, TypeDeclaration *decl)
{
    absorb_policies(p, decl->annotations, decl);
    for (Id i = 0; i < decl->shape.fields.count; ++i)
        absorb_policies(p, decl->shape.fields.data[i].annotations, NULL);
    for (Id i = 0; i < decl->methods.count; ++i)
        absorb_policies(p, decl->methods.data[i]->annotations, NULL);
    if (decl->release_routine)
        absorb_policies(p, decl->release_routine->annotations, NULL);
}

static void check_declaration(Parser *p, TypeDeclaration *decl)
{
    check_applied(p, decl->annotations, ANN_TYPE, NULL, true);
    for (Id i = 0; i < decl->shape.fields.count; ++i)
        check_applied(p, decl->shape.fields.data[i].annotations, ANN_FIELD, NULL, decl->shape.fields.data[i].visible);
    for (Id i = 0; i < decl->methods.count; ++i)
        check_applied(p, decl->methods.data[i]->annotations, ANN_METHOD, decl->methods.data[i], decl->methods.data[i]->visible);
    if (decl->release_routine)
        check_applied(p, decl->release_routine->annotations, ANN_METHOD, decl->release_routine, false);
}

void check_annotations(Parser *p)
{
    Compiler *c = p->c;
    const Unit *unit = p->unit;
    for (Id i = unit->declarations.first; i < unit->declarations.end; ++i)
        absorb_declaration(p, c->declarations.data[i]);
    for (Id i = unit->routines.first; i < unit->routines.end; ++i)
        absorb_policies(p, c->routines.data[i]->annotations, NULL);
    for (Id i = unit->declarations.first; i < unit->declarations.end; ++i)
        check_declaration(p, c->declarations.data[i]);
    for (Id i = unit->routines.first; i < unit->routines.end; ++i) {
        Function *fn = c->routines.data[i];
        check_applied(p, fn->annotations, ANN_ROUTINE, fn, true);
    }
}
