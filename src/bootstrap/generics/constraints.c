/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#generics) */

#include "compiler.h"

static bool implies(Constraint provided, Constraint required)
{
    if (provided == required || required == CONSTRAINT_ANY)
        return true;
    if (provided == CONSTRAINT_INTEGRAL)
        return required >= CONSTRAINT_PRINTABLE && required <= CONSTRAINT_NUMERIC;
    if (provided == CONSTRAINT_ERROR)
        return required == CONSTRAINT_PRINTABLE;
    return provided >= required && provided <= CONSTRAINT_NUMERIC;
}

static bool satisfies(Compiler *c, Id type, Constraint constraint)
{
    if (type == NONE || type == TY_VOID)
        return false;
    if (constraint == CONSTRAINT_ANY)
        return true;
    Type *layout = type_at(c, type);
    if (layout && layout->kind == TY_PARAMETER)
        return implies(layout->first, constraint);

    if (constraint == CONSTRAINT_ERROR)
        return layout && layout->kind == TY_ENUM && layout->error;
    bool number = type >= FPAS_TYPE_INT8 && type <= FPAS_TYPE_DECIMAL;
    if (constraint == CONSTRAINT_INTEGRAL)
        return type >= FPAS_TYPE_INT8 && type <= FPAS_TYPE_UINT128;
    if (constraint == CONSTRAINT_NUMERIC)
        return number;
    if (constraint == CONSTRAINT_COMPARABLE) {
        if (layout && layout->kind == TY_DISTINCT)
            return satisfies(c, layout->first, constraint);
        return number || type == TY_STRING || type == TY_CHAR ||
               (layout && (layout->kind == TY_SUBRANGE ||
                           (layout->kind == TY_ENUM && !layout->payload && !layout->error)));
    }
    if (!layout || layout->visit == c->type_walk)
        return true;
    layout->visit = c->type_walk;
    switch (layout->kind) {
    case TY_CALL:
        return false;
    case TY_ARRAY: case TY_OPTION:
        return satisfies(c, layout->first, constraint);
    case TY_DICT: case TY_RESULT:
        return satisfies(c, layout->first, constraint) && satisfies(c, layout->second, constraint);
    case TY_RECORD:
        /* The field walk below already visits nested resource types. */
        if (layout->declaration && layout->declaration->release_routine)
            return false;
        for (Id i = 0; i < layout->fields.count; ++i)
            if (!satisfies(c, layout->fields.data[i].type, constraint))
                return false;
        break;
    case TY_ENUM:
        for (Id i = 0; i < layout->variants.count; ++i) {
            const Variant *variant = &layout->variants.data[i];
            for (Id j = 0; j < variant->fields.count; ++j)
                if (!satisfies(c, variant->fields.data[j].type, constraint))
                    return false;
        }
        break;
    }
    return true;
}

bool satisfies_constraint(Compiler *c, Id type, Constraint constraint)
{
    ++c->type_walk;
    return satisfies(c, type, constraint);
}

/* Return the application of constraint with its arguments resolved under bindings. */
static Id resolved_constraint(Compiler *c, Id application, const TypeBindings *bindings, Position pos)
{
    const Type *clause = type_at(c, application);
    TypeDeclaration *constraint = clause->declaration;
    Id count = constraint->parameters.items.count;
    Id *arguments = count ? allocate(c, count, sizeof(*arguments)) : NULL;
    for (Id i = 0; i < count; ++i)
        arguments[i] = resolve_type(c, clause->arguments[i], bindings, pos);
    return applied_type(c, constraint, arguments);
}

Id declared_constraint(Compiler *c, Id type, TypeDeclaration *constraint)
{
    const Type *layout = type_at(c, type);
    if (!layout)
        return NONE;
    if (layout->kind == TY_PARAMETER) {
        for (Id i = 0; i < layout->requirements.count; ++i) {
            Id bound = layout->requirements.data[i];
            if (type_at(c, bound)->declaration == constraint)
                return resolved_constraint(c, bound, NULL, constraint->pos);
        }
        return NONE;
    }
    TypeDeclaration *decl = layout->declaration;
    if (layout->kind != TY_RECORD || !decl)
        return NONE;
    for (Id i = 0; i < decl->constraints.count; ++i) {
        if (type_at(c, decl->constraints.data[i])->declaration != constraint)
            continue;
        const TypeBindings bindings = {.parameters = decl->parameters, .arguments = layout->arguments};
        return resolved_constraint(c, decl->constraints.data[i], &bindings, decl->pos);
    }
    return NONE;
}

bool satisfies_user_constraint(Compiler *c, Id type, Id required, const TypeBindings *bindings)
{
    const Type *wanted = type_at(c, required);
    TypeDeclaration *constraint = wanted->declaration;
    Id found = declared_constraint(c, type, constraint);
    if (found == NONE)
        return false;
    const Type *declared = type_at(c, found);
    for (Id i = 0; i < constraint->parameters.items.count; ++i)
        if (canonical_type(c, resolve_type(c, wanted->arguments[i], bindings, constraint->pos)) !=
            canonical_type(c, declared->arguments[i]))
            return false;
    return true;
}

/* Compare one record method with the constraint member it implements. The constraint side is
 * resolved with the clause arguments and the record type as receiver.
 */
static void check_member(Compiler *c, TypeDeclaration *decl, TypeDeclaration *constraint,
                         const TypeBindings *member_bindings, const Function *member)
{
    const char *record = spelling(c, decl->name);
    const char *name = spelling(c, member->name);
    const char *required = spelling(c, constraint->name);
    Function *method = find_method(decl, member->name, member->instance);
    if (!method)
        fail(c, decl->pos, "%s needs the method %s for the constraint %s", record, name, required);
    if (!method->visible || method->generic.items.count)
        fail(c, method->pos, "The method %s implements %s and must be public and non-generic", name, required);
    bool same = method->parameters.count == member->parameters.count &&
                resolve_type(c, method->result, NULL, method->pos) ==
                    resolve_type(c, member->result, member_bindings, member->pos);
    for (Id i = member->instance ? 1 : 0; same && i < member->parameters.count; ++i) {
        const Field *mine = &method->parameters.data[i], *theirs = &member->parameters.data[i];
        same = mine->borrow == theirs->borrow &&
               resolve_type(c, mine->type, NULL, method->pos) ==
                   resolve_type(c, theirs->type, member_bindings, member->pos);
    }
    if (!same)
        fail(c, method->pos, "The method %s does not match its signature in the constraint %s", name, required);
}

void check_constraint_clauses(Compiler *c)
{
    for (Id i = 0; i < c->declarations.count; ++i) {
        TypeDeclaration *decl = c->declarations.data[i];
        if (decl->shape.kind != TY_RECORD || !decl->constraints.count)
            continue;
        Id self = resolve_type(c, applied_type(c, decl, decl->parameters.items.data), NULL, decl->pos);
        for (Id j = 0; j < decl->constraints.count; ++j) {
            const Type *clause = type_at(c, resolved_constraint(c, decl->constraints.data[j], NULL, decl->pos));
            TypeDeclaration *constraint = clause->declaration;
            const TypeBindings owner = {.parameters = constraint->parameters, .arguments = clause->arguments};
            TypeBindings receiver = {.parent = &owner, .arguments = &self};
            receiver.parameters.items.data = &constraint->self;
            receiver.parameters.items.count = 1;
            for (Id k = 0; k < constraint->methods.count; ++k)
                check_member(c, decl, constraint, &receiver, constraint->methods.data[k]);
        }
    }
}
