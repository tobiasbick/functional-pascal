/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"
#include "lowering/emit.h"

#include <string.h>

TypeDeclaration *find_type_declaration(Compiler *c, Unit *unit, Id name)
{
    if (!unit)
        return NULL;
    for (Id i = unit->declarations.first; i < unit->declarations.end; ++i) {
        TypeDeclaration *decl = c->declarations.data[i];
        if (decl->name == name)
            return decl;
    }
    return NULL;
}

Id primitive_type(Compiler *c, Id name)
{
    if (name == NONE)
        return NONE;
    if (c->primitive_names[TY_INT] == c->primitive_names[TY_UINT]) {
        for (Id id = 0; id < FPAS_FIRST_DESCRIPTOR; ++id) {
            const char *primitive = fpas_type_name(id);
            c->primitive_names[id] = primitive != NULL ? name_id(c, primitive) : NONE;
        }
    }
    for (Id id = TY_VOID; id < FPAS_FIRST_DESCRIPTOR; ++id) {
        if (c->primitive_names[id] == name)
            return id;
    }
    return NONE;
}

Id unqualified_name(Parser *p, const char *role)
{
    Position pos = position(p);
    Id name = declaration_name(p);
    const char *conflict = NULL;
    if (find_import(p->unit, name))
        conflict = "a unit alias";
    else if (primitive_type(p->c, name) != NONE)
        conflict = "a built-in type";
    else if (find_type_declaration(p->c, p->unit, name))
        conflict = "a visible type";
    else if (lookup_type_parameter(p->c, p->generic, name) != NONE)
        conflict = "a visible type parameter";
    if (conflict)
        fail(p->c, pos, "The %s %s conflicts with %s. Choose a different %s name and update its references.",
             role, spelling(p->c, name), conflict, role);
    return name;
}

void check_unit_names(Parser *p)
{
    /* A parameter must also be distinct from declarations later in the unit. */
    uint32_t mark = 0;
    uint32_t *declared = p->values.count ? acquire_name_marks(p->c, &mark) : NULL;
    for (Id i = 0; i < p->values.count; ++i) {
        Id index = p->values.data[i];
        Token name = p->unit->tokens.data[index];
        if (declared[name.name] == mark) {
            Token keyword = p->unit->tokens.data[index - 1];
            bool library = strcmp(spelling(p->c, keyword.name), "library") == 0;
            fail(p->c, (Position){p->unit, name.offset}, library ? "Duplicate C library %s" : "Duplicate name %s",
                 spelling(p->c, name.name));
        }
        declared[name.name] = mark;
    }
    for (Id i = 0; i < p->parameters.count; ++i) {
        ParameterName param = p->parameters.data[i];
        Token name = p->unit->tokens.data[param.token];
        Position pos = {p->unit, name.offset};
        if (declared && param.routine && !param.routine->external && declared[name.name] == mark)
            fail(p->c, pos, "Duplicate name %s", spelling(p->c, name.name));
        if (param.callback != NONE) {
            const Type *type = type_at(p->c, resolve_type(p->c, param.callback, NULL, pos));
            if (!type || type->kind != TY_CALL)
                fail(p->c, pos, "escaping requires a callback parameter");
        }
    }
}

void check_binding_name(Generator *g, Id name, Position pos)
{
    Expr binding = {.kind = EX_NAME, .name = name, .pos = pos};
    if (reference(g, &binding).kind != REF_NONE || find_import(g->unit, name) ||
        find_library(g->c, g->unit, name) != NONE)
        fail(g->c, pos, "Duplicate name %s", spelling(g->c, name));
}
