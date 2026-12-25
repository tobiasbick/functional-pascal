/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#generics) */

#include "lowering/emit.h"

#include <string.h>

Id type_parameter(Compiler *c, Id name, Constraint constraint)
{
    Type *type = allocate(c, 1, sizeof(*type));
    *type = (Type){.kind = TY_PARAMETER, .name = name, .first = constraint, .second = NONE};
    return add_symbolic_type(c, type);
}

Id lookup_type_parameter(Compiler *c, const TypeParameters *scope, Id name)
{
    for (; scope; scope = scope->parent)
        for (Id i = 0; i < scope->items.count; ++i)
            if (type_at(c, scope->items.data[i])->name == name)
                return scope->items.data[i];
    return NONE;
}

Id applied_type(Compiler *c, TypeDeclaration *declaration, Id *arguments)
{
    Id count = declaration->parameters.items.count;
    for (Id id = declaration->applications; id;) {
        const Type *type = type_at(c, id);
        if (!count || memcmp(type->arguments, arguments, count * sizeof(Id)) == 0)
            return id;
        id = type->next_interned;
    }
    Type *type = allocate(c, 1, sizeof(*type));
    *type = (Type){.kind = TY_APPLICATION, .declaration = declaration, .arguments = arguments,
                   .next_interned = declaration->applications};
    declaration->applications = add_symbolic_type(c, type);
    return declaration->applications;
}

static Id substituted(Id type, const TypeBindings *scope)
{
    for (; scope; scope = scope->parent) {
        for (Id i = 0; i < scope->parameters.items.count; ++i)
            if (scope->parameters.items.data[i] == type)
                return scope->arguments[i] == NONE ? type : scope->arguments[i];
    }
    return type;
}

static Id resolve(Compiler *c, Id type, const TypeBindings *scope, Position pos, unsigned depth);

static int64_t subrange_bound(Compiler *c, Unit *unit, Expr *bound)
{
    Function routine = {0};
    Generator scope = {.c = c, .unit = unit, .fn = &routine};
    FpasBits bits;
    if (!scalar_constant(&scope, bound, TY_INT, &bits))
        fail(c, bound->pos, "Subrange bounds must be int64 constants");
    return fpas_signed_int64(bits.low);
}

static Id instantiate(Compiler *c, Type *application, const TypeBindings *scope, Position pos, unsigned depth)
{
    TypeDeclaration *decl = application->declaration;
    Type *shape = &decl->shape;
    if (shape->kind == TY_CONSTRAINT)
        fail(c, pos, "The constraint %s cannot be used as a type", spelling(c, decl->name));
    Id count = decl->parameters.items.count;
    if (!count && decl->instances.count)
        return decl->instances.data[0];
    if (shape->kind == TY_ALIAS) {
        /* Aliases have no parameters or layout of their own. */
        Id target = resolve(c, shape->first, NULL, decl->pos, depth + 1);
        if (!decl->instances.count)
            PUSH(c, decl->instances, target);
        return target;
    }
    Id *args = count ? allocate(c, count, sizeof(*args)) : NULL;
    bool abstract = false;
    for (Id i = 0; i < count; ++i) {
        Id param = decl->parameters.items.data[i];
        args[i] = resolve(c, application->arguments[i], scope, pos, depth + 1);
        if (!satisfies_constraint(c, args[i], type_at(c, param)->first))
            fail(c, pos, "Type argument does not satisfy the constraint on %s", spelling(c, type_at(c, param)->name));
        abstract |= symbolic_type(args[i]);
    }
    const TypeBindings bindings = {.parameters = decl->parameters, .arguments = args};
    for (Id i = 0; i < count; ++i) {
        const Type *param = type_at(c, decl->parameters.items.data[i]);
        for (Id j = 0; j < param->requirements.count; ++j)
            if (!satisfies_user_constraint(c, args[i], param->requirements.data[j], &bindings))
                fail(c, pos, "Type argument does not satisfy the constraint on %s", spelling(c, param->name));
    }
    Id canonical = 0;
    for (Id i = 0; i < decl->instances.count; ++i) {
        Id id = decl->instances.data[i];
        Type *type = type_at(c, id);
        if (memcmp(args, type->arguments, count * sizeof(Id)) == 0)
            return id;
        Id index = 0;
        while (index < count && canonical_type(c, args[index]) == canonical_type(c, type->arguments[index]))
            ++index;
        if (index == count && !type->canonical)
            canonical = id;
    }
    Type *instance = allocate(c, 1, sizeof(*instance));
    *instance = *shape;
    instance->declaration = decl;
    instance->arguments = args;
    instance->canonical = canonical;
    Id id = NONE;
    if (instance->kind == TY_RECORD || instance->kind == TY_ENUM) {
        /* Reserve the exact specialization so its members can refer back to it. */
        id = abstract ? add_symbolic_type(c, instance) : add_type(c, instance);
        PUSH(c, decl->instances, id);
    }
    switch (instance->kind) {
    case TY_DISTINCT:
        instance->first = resolve(c, instance->first, &bindings, decl->pos, depth + 1);
        if (!(instance->first == TY_STRING || instance->first == TY_BOOL ||
              (instance->first >= FPAS_TYPE_INT8 && instance->first <= FPAS_TYPE_DECIMAL)))
            fail(c, decl->pos, "Distinct base must be a numeric type, string or boolean");
        break;
    case TY_RECORD:
        instance->fields.data = NULL;
        instance->fields.count = instance->fields.capacity = 0;
        for (Id i = 0; i < shape->fields.count; ++i) {
            Field field = shape->fields.data[i];
            field.type = resolve(c, field.type, &bindings, decl->pos, depth + 1);
            PUSH(c, instance->fields, field);
        }
        break;
    case TY_OPAQUE:
        break;
    case TY_SUBRANGE:
        if (resolve(c, instance->first, &bindings, decl->pos, depth + 1) != TY_INT)
            fail(c, decl->pos, "Subrange base must be int64");
        instance->low = subrange_bound(c, decl->unit, decl->range_low);
        instance->high = subrange_bound(c, decl->unit, decl->range_high);
        if (instance->low > instance->high)
            fail(c, decl->pos, "Invalid subrange bounds");
        break;
    case TY_ENUM:
        instance->variants.data = NULL;
        instance->variants.count = instance->variants.capacity = 0;
        for (Id i = 0; i < shape->variants.count; ++i) {
            Variant source = shape->variants.data[i];
            Variant variant = {.name = source.name, .ordinal = source.ordinal, .message = source.message};
            for (Id j = 0; j < source.fields.count; ++j) {
                Field field = source.fields.data[j];
                field.type = resolve(c, field.type, &bindings, decl->pos, depth + 1);
                if (instance->error) {
                    bool cause = strcmp(spelling(c, field.name), "Cause") == 0;
                    Constraint required = cause ? CONSTRAINT_ERROR : CONSTRAINT_PRINTABLE;
                    if (!satisfies_constraint(c, field.type, required))
                        fail(c, decl->pos, cause ? "The Cause field must have an Error type" :
                             "An error payload field must have a Printable type");
                }
                PUSH(c, variant.fields, field);
            }
            PUSH(c, instance->variants, variant);
        }
        break;
    }
    if (id == NONE) {
        id = abstract ? add_symbolic_type(c, instance) : add_type(c, instance);
        PUSH(c, decl->instances, id);
    }
    return id;
}

static Id resolve(Compiler *c, Id type, const TypeBindings *scope, Position pos, unsigned depth)
{
    Type *layout = type_at(c, type);
    if (!layout)
        return type;
    if (depth > 128)
        fail(c, pos, "Recursive alias or generic type instantiation depth limit exceeded");
    switch (layout->kind) {
    case TY_PARAMETER:
        return substituted(type, scope);
    case TY_APPLICATION:
        return instantiate(c, layout, scope, pos, depth);
    case TY_CPOINTER: {
        Id target = resolve(c, layout->first, scope, pos, depth + 1);
        check_c_pointer_target(c, target, pos);
        return compound(c, TY_CPOINTER, target, 0);
    }
    case TY_ARRAY: case TY_OPTION:
        return compound(c, layout->kind, resolve(c, layout->first, scope, pos, depth + 1), 0);
    case TY_DICT: case TY_RESULT: {
        Id first = resolve(c, layout->first, scope, pos, depth + 1);
        Id second = resolve(c, layout->second, scope, pos, depth + 1);
        if (layout->kind == TY_DICT && !satisfies_constraint(c, first, CONSTRAINT_EQUATABLE))
            fail(c, pos, "Dictionary keys must have an Equatable type");
        Type *failure = layout->kind == TY_RESULT ? type_at(c, second) : NULL;
        if (failure && failure->kind == TY_PARAMETER && !satisfies_constraint(c, second, CONSTRAINT_ERROR))
            fail(c, pos, "A generic result error parameter requires the Error constraint");
        return compound(c, layout->kind, first, second);
    }
    case TY_CALL: {
        if (!symbolic_type(type))
            return type;
        Function fn = {.result = resolve(c, layout->first, scope, pos, depth + 1)};
        for (Id i = 0; i < layout->fields.count; ++i) {
            Field field = layout->fields.data[i];
            field.type = resolve(c, field.type, scope, pos, depth + 1);
            field.resource = owned_type(c, field.type);
            if (field.resource && field.borrow)
                fail(c, pos, "A resource cannot be passed as var");
            PUSH(c, fn.parameters, field);
        }
        return signature(c, &fn);
    }
    default:
        if (layout->declaration && symbolic_type(type))
            return instantiate(c, layout, scope, pos, depth);
        return type;
    }
}

Id resolve_type(Compiler *c, Id type, const TypeBindings *scope, Position pos)
{
    return resolve(c, type, scope, pos, 0);
}
