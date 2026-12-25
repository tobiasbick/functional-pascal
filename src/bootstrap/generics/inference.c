/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#generics) */

#include "generics/inference.h"

TypeBindings inference_bindings(Compiler *c, TypeParameters parameters, const TypeBindings *parent)
{
    Id *args = parameters.items.count ? allocate(c, parameters.items.count, sizeof(*args)) : NULL;
    for (Id i = 0; i < parameters.items.count; ++i)
        args[i] = NONE;
    return (TypeBindings){.parameters = parameters, .arguments = args, .parent = parent};
}

/* Bind the arguments of a user constraint from the `is` clause of an inferred argument. */
static void infer_constraints(Compiler *c, TypeBindings *bindings, Position pos)
{
    for (Id i = 0; i < bindings->parameters.items.count; ++i) {
        const Type *param = type_at(c, bindings->parameters.items.data[i]);
        if (bindings->arguments[i] == NONE)
            continue;
        for (Id k = 0; k < param->requirements.count; ++k) {
            const Type *wanted = type_at(c, param->requirements.data[k]);
            Id found = declared_constraint(c, bindings->arguments[i], wanted->declaration);
            if (found == NONE)
                continue;
            const Type *declared = type_at(c, found);
            for (Id j = 0; j < wanted->declaration->parameters.items.count; ++j)
                infer_type(c, bindings, wanted->arguments[j], declared->arguments[j], pos);
        }
    }
}

bool complete_inference(Compiler *c, TypeBindings *bindings, Position pos, bool probe)
{
    infer_constraints(c, bindings, pos);
    for (Id i = 0; i < bindings->parameters.items.count; ++i) {
        const Type *param = type_at(c, bindings->parameters.items.data[i]);
        Id actual = bindings->arguments[i];
        if (actual == NONE) {
            if (probe)
                return false;
            fail(c, pos, "Cannot infer type argument for %s", spelling(c, param->name));
        }
        bool valid = satisfies_constraint(c, actual, param->first);
        for (Id j = 0; valid && j < param->requirements.count; ++j)
            valid = satisfies_user_constraint(c, actual, param->requirements.data[j], bindings);
        if (!valid)
            fail(c, pos, "Type argument does not satisfy the constraint on %s", spelling(c, param->name));
    }
    return true;
}

static bool unresolved(const TypeBindings *context, Id type)
{
    for (; context; context = context->parent)
        for (Id i = 0; i < context->parameters.items.count; ++i)
            if (context->parameters.items.data[i] == type)
                return context->arguments[i] == NONE;
    return false;
}

static void match(Compiler *c, TypeBindings *bindings, const TypeBindings *context,
                  Id formal, Id actual, Position pos, unsigned depth)
{
    if (actual == NONE || depth > 128 || (symbolic_type(actual) && unresolved(context, actual)))
        return;
    for (const TypeBindings *scope = bindings; scope; scope = scope->parent) {
        for (Id i = 0; i < scope->parameters.items.count; ++i) {
            if (scope->parameters.items.data[i] != formal)
                continue;
            Id *bound = &scope->arguments[i];
            if (*bound == NONE)
                *bound = actual;
            else if (canonical_type(c, *bound) != canonical_type(c, actual))
                fail(c, pos, "Argument type does not match the inferred generic type");
            return;
        }
    }
    const Type *shape = type_at(c, formal);
    const Type *type = type_at(c, actual);
    if (!shape || !type)
        return;
    if (shape->declaration && shape->declaration == type->declaration) {
        Id count = shape->declaration->parameters.items.count;
        for (Id i = 0; i < count; ++i)
            match(c, bindings, context, shape->arguments[i], type->arguments[i], pos, depth + 1);
        return;
    }
    if (shape->kind != type->kind)
        return;
    switch (shape->kind) {
    case TY_ARRAY: case TY_OPTION: case TY_CPOINTER:
        match(c, bindings, context, shape->first, type->first, pos, depth + 1);
        break;
    case TY_DICT: case TY_RESULT:
        match(c, bindings, context, shape->first, type->first, pos, depth + 1);
        match(c, bindings, context, shape->second, type->second, pos, depth + 1);
        break;
    case TY_CALL:
        if (shape->fields.count != type->fields.count)
            return;
        match(c, bindings, context, shape->first, type->first, pos, depth + 1);
        for (Id i = 0; i < shape->fields.count; ++i)
            match(c, bindings, context, shape->fields.data[i].type, type->fields.data[i].type, pos, depth + 1);
        break;
    }
}

void infer_type(Compiler *c, TypeBindings *bindings, Id formal, Id actual, Position pos)
{
    match(c, bindings, NULL, formal, actual, pos, 0);
}

void infer_context(Generator *g, TypeBindings *bindings, Id formal, Id actual, Position pos)
{
    match(g->c, bindings, g->inference_context, formal, actual, pos, 0);
}

static bool fractional(Expr *value)
{
    switch (value->kind) {
    case EX_REAL: return true;
    case EX_UNARY: return fractional(value->left);
    case EX_BINARY: return fractional(value->left) || fractional(value->right);
    case EX_ARRAY: case EX_DICT:
        for (Id i = 0; i < value->arguments.count; ++i)
            if (fractional(value->arguments.data[i].value))
                return true;
        break;
    case EX_IF:
        return fractional(value->right) || fractional(value->third);
    }
    return false;
}

static void infer_argument(Generator *g, TypeBindings *bindings, Field field, Expr *value, unsigned pass)
{
    Id known = NONE;
    if (pass != 0) {
        Id formal = resolve_type(g->c, field.type, bindings, value->pos);
        if (!symbolic_type(formal) || formal != field.type)
            known = formal;
    }
    const TypeBindings *outer = g->inference_context;
    if (known != NONE)
        g->inference_context = bindings;
    Id actual = hint(g, value, known);
    g->inference_context = outer;
    if (actual == NONE && (pass == 3 || (pass == 2 && fractional(value))))
        actual = default_hint(g, value);
    match(g->c, bindings, known != NONE ? bindings : NULL, field.type, actual, value->pos, 0);
}

void infer_arguments(Generator *g, TypeBindings *bindings, Expr *call, Field *fields,
                     Id count, Id offset)
{
    Id available = count - offset;
    bool *used = allocate(g->c, available, sizeof(*used));
    Id *slots = allocate(g->c, call->arguments.count, sizeof(*slots));
    Id next = 0;
    for (Id i = 0; i < call->arguments.count; ++i) {
        Argument arg = call->arguments.data[i];
        Id index = argument_index(g->c, arg, next, offset ? fields + offset : fields, available);
        slots[i] = index + offset;
        used[index] = true;
        while (next < available && used[next])
            ++next;
    }
    for (unsigned pass = 0; pass < 5; ++pass) {
        for (Id i = 0; i < call->arguments.count; ++i) {
            Argument arg = call->arguments.data[i];
            infer_argument(g, bindings, fields[slots[i]], arg.value, pass);
        }
    }
}

Reference infer_constructor(Generator *g, Reference ref, Expr *expr, Id expected, bool probe)
{
    if (ref.kind == REF_TYPE || ref.kind == REF_TYPE_TEMPLATE) {
        const Type *type = ref.kind == REF_TYPE ? type_at(g->c, ref.id) : &g->c->declarations.data[ref.id]->shape;
        if (type && type->kind == TY_RECORD && !(type->declaration && type->declaration->annotation)) {
            for (Id i = 0; i < expr->arguments.count; ++i) {
                Argument arg = expr->arguments.data[i];
                if (arg.name == NONE)
                    fail(g->c, arg.value->pos, "Expected a field initializer");
            }
        }
    }
    if (ref.kind != REF_TYPE_TEMPLATE && ref.kind != REF_VARIANT_TEMPLATE)
        return ref;
    TypeDeclaration *decl = g->c->declarations.data[ref.id];
    TypeBindings bindings = inference_bindings(g->c, decl->parameters, NULL);
    Id shape = applied_type(g->c, decl, decl->parameters.items.data);
    infer_context(g, &bindings, shape, expected, expr->pos);
    if (ref.kind == REF_VARIANT_TEMPLATE) {
        const Variant *variant = &decl->shape.variants.data[ref.tag];
        infer_arguments(g, &bindings, expr, variant->fields.data, variant->fields.count, 0);
    } else if (decl->shape.kind == TY_RECORD) {
        infer_arguments(g, &bindings, expr, decl->shape.fields.data, decl->shape.fields.count, 0);
    }
    if (!complete_inference(g->c, &bindings, expr->pos, probe))
        return (Reference){0};
    Id type = resolve_type(g->c, shape, &bindings, expr->pos);
    return (Reference){ref.kind == REF_TYPE_TEMPLATE ? REF_TYPE : REF_VARIANT, type, ref.tag};
}
