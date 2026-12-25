/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#reflection) */

#include "reflection.h"

#include <string.h>

Id reflection_layout(Compiler *c, const char *name, Position pos)
{
    Id unit_name = name_id(c, "Std.Reflection");
    for (Id i = 0; i < c->units.count; ++i) {
        Unit *unit = c->units.data[i];
        if (unit->import_name == unit_name) {
            TypeDeclaration *decl = find_type_declaration(c, unit, name_id(c, name));
            if (decl)
                return resolve_type(c, applied_type(c, decl, NULL), NULL, pos);
            break;
        }
    }
    fail(c, pos, "Import Std.Reflection from the SDK to use runtime reflection");
}

Id reflection_name(Compiler *c, Unit *unit, Id name)
{
    if (!unit || unit->import_name == NONE)
        return name;
    FpasString prefix = c->strings.data[unit->import_name];
    FpasString member = c->strings.data[name];
    if (prefix.length >= SIZE_MAX - member.length)
        fail(c, (Position){0}, "String too large");
    char *text = allocate(c, prefix.length + member.length + 1, 1);
    memcpy(text, prefix.bytes, prefix.length);
    text[prefix.length] = '.';
    memcpy(text + prefix.length + 1, member.bytes, member.length);
    return intern(c, text, prefix.length + member.length + 1);
}

Value reflection_aggregate(Generator *g, Id type, const Value *values, Id count)
{
    Id base = count ? g->fn->registers.count : 0;
    for (Id i = 0; i < count; ++i) {
        Value item = slot(g, values[i].type);
        EMIT(g, COPY, item.reg, values[i].reg, 0, 0);
    }
    Value result = slot(g, type);
    EMIT(g, MAKE_AGGREGATE, result.reg, base, count, 0);
    return result;
}

Value reflection_option(Generator *g, Id type, Value item)
{
    Value result = slot(g, type);
    if (item.reg == NONE)
        EMIT(g, MAKE_VARIANT, result.reg, 0, 0, 0);
    else
        EMIT(g, MAKE_VARIANT, result.reg, 1, item.reg, 1);
    return result;
}

Id reflection_literal_type(Generator *g, Expr *expr)
{
    if (expr->kind != EX_FIELD || strcmp(spelling(g->c, expr->name), "typeinfo") != 0)
        return NONE;
    Reference base = reference(g, expr->left);
    return base.kind == REF_TYPE ? base.id : NONE;
}

static Value field_info(Generator *g, Id type, Field field)
{
    Value values[] = {load_constant(g, TY_STRING, field.name), load_constant(g, TY_INT, canonical_type(g->c, field.type)),
                      load_constant(g, TY_INT, field.annotations ? field.annotations->site : 0)};
    return reflection_aggregate(g, type, values, 3);
}

static Value method_info(Generator *g, Id type, Function *fn)
{
    ReflectionValues parameters = {0};
    for (Id i = fn->instance ? 1 : 0; i < fn->parameters.count; ++i)
        PUSH(g->c, parameters, load_constant(g, TY_INT, canonical_type(g->c, fn->parameters.data[i].type)));
    Value types = reflection_aggregate(g, compound(g->c, TY_ARRAY, TY_INT, 0), parameters.data, parameters.count);
    Value values[] = {load_constant(g, TY_STRING, fn->name), load_constant(g, TY_BOOL, !fn->instance),
        load_constant(g, TY_INT, canonical_type(g->c, fn->result)), types,
        load_constant(g, TY_INT, fn->annotations ? fn->annotations->site : 0)};
    return reflection_aggregate(g, type, values, 5);
}

Value reflection_literal(Generator *g, Expr *expr, Id described)
{
    Compiler *c = g->c;
    Position pos = expr->pos;
    Id type = reflection_layout(c, "TypeInfo", pos);
    Id field_type = reflection_layout(c, "FieldInfo", pos);
    Id method_type = reflection_layout(c, "MethodInfo", pos);
    Type *layout = type_at(c, described);
    if (layout && layout->kind == TY_OPAQUE)
        fail(c, pos, "An opaque C type can only appear as a cpointer target");
    Expr *base = expr->left;
    Unit *unit = g->unit;
    if (base->kind == EX_FIELD && base->left->kind == EX_NAME) {
        const Import *import = find_import(g->unit, base->left->name);
        unit = import ? import->unit : NULL;
    }
    Id name = reflection_name(c, find_type_declaration(c, unit, base->name) ? unit : NULL, base->name);
    TypeDeclaration *decl = layout ? layout->declaration : NULL;
    ReflectionValues fields = {0}, methods = {0};
    if (!g->fn->checking && layout && layout->kind == TY_RECORD) {
        for (Id i = 0; i < layout->fields.count; ++i) {
            Field field = layout->fields.data[i];
            if (field.visible)
                PUSH(c, fields, field_info(g, field_type, field));
        }
        for (Id i = 0; decl && i < decl->methods.count; ++i) {
            Function *def = decl->methods.data[i];
            if (def->visible && !def->generic.items.count) {
                Expr call = {.pos = pos};
                Function *fn = specialize(g, def, &call, NULL, described, NONE, false, false);
                PUSH(c, methods, method_info(g, method_type, fn));
            }
        }
    }
    Value members = reflection_aggregate(g, compound(c, TY_ARRAY, field_type, 0), fields.data, fields.count);
    Value routines = reflection_aggregate(g, compound(c, TY_ARRAY, method_type, 0), methods.data, methods.count);
    Value values[] = {load_constant(g, TY_STRING, name), load_constant(g, TY_INT, canonical_type(g->c, described)), members, routines,
        load_constant(g, TY_INT, decl && decl->annotations ? decl->annotations->site : 0)};
    return reflection_aggregate(g, type, values, 5);
}
