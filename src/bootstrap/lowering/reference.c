/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

#include <string.h>

static Reference scoped(Generator *g, Unit *unit, Id name, Position pos)
{
    Compiler *c = g->c;
    for (Id i = unit->globals.first; i < unit->globals.end; ++i) {
        Global *global = c->globals.data[i];
        if (global->name == name && (unit == g->unit || global->visible)) {
            if (global->external)
                fail(c, pos, "External C data access requires the self-hosted compiler");
            return (Reference){REF_GLOBAL, i, 0};
        }
    }
    for (Id i = unit->routines.first; i < unit->routines.end; ++i) {
        Function *fn = c->routines.data[i];
        if (fn->name == name && (unit == g->unit || fn->visible)) {
            if (fn->variadic)
                fail(c, pos, "Variadic C calls require the self-hosted compiler");
            return (Reference){REF_ROUTINE, fn->index, 0};
        }
    }
    TypeDeclaration *decl = find_type_declaration(c, unit, name);
    if (decl && (unit == g->unit || decl->visible)) {
        if (decl->parameters.items.count)
            return (Reference){REF_TYPE_TEMPLATE, decl->index, 0};
        Id type = resolve_type(c, applied_type(c, decl, NULL), NULL, pos);
        return (Reference){REF_TYPE, type, 0};
    }
    if (unit != g->unit)
        fail(c, pos, "Unit does not export %s", spelling(c, name));
    Id type = primitive_type(c, name);
    if (type != NONE && type != TY_VOID)
        return (Reference){REF_TYPE, type, 0};
    return (Reference){0};
}

static Reference builtin(Id id)
{
    return (Reference){REF_BUILTIN, id, 0};
}

static Reference name_reference(Generator *g, Expr *expr)
{
    Id name = expr->name;
    for (Id i = g->locals.count; i > 0; --i)
        if (g->locals.data[i - 1].name == name)
            return (Reference){REF_LOCAL, i - 1, 0};
    for (Function *fn = g->fn; fn; fn = fn->parent)
        for (Id i = 0; i < fn->nested.count; ++i)
            if (fn->nested.data[i]->name == name)
                return (Reference){REF_ROUTINE, fn->nested.data[i]->index, 0};
    for (const TypeBindings *scope = generator_bindings(g); scope; scope = scope->parent)
        for (Id i = 0; i < scope->parameters.items.count; ++i) {
            Id param = scope->parameters.items.data[i];
            if (type_at(g->c, param)->name == name)
                return (Reference){REF_TYPE, resolve_type(g->c, param, generator_bindings(g), expr->pos), 0};
        }
    Reference result = scoped(g, g->unit, name, expr->pos);
    if (result.kind != REF_NONE)
        return result;
    const char *text = spelling(g->c, name);
    if (strcmp(text, "Some") == 0) return builtin(BI_SOME);
    if (strcmp(text, "None") == 0) return builtin(BI_NONE);
    if (strcmp(text, "Ok") == 0) return builtin(BI_OK);
    if (strcmp(text, "Error") == 0) return builtin(BI_ERROR);
    if (strcmp(text, "panic") == 0) return builtin(BI_PANIC);
    return (Reference){0};
}

Function *find_method(TypeDeclaration *owner, Id name, bool instance)
{
    if (!owner)
        return NULL;
    for (Id i = 0; i < owner->methods.count; ++i) {
        Function *fn = owner->methods.data[i];
        if (fn->name == name && fn->instance == instance)
            return fn;
    }
    return NULL;
}

static Reference type_member(Generator *g, Reference parent, Expr *expr)
{
    if (parent.kind != REF_TYPE && parent.kind != REF_TYPE_TEMPLATE)
        return (Reference){0};
    bool generic = parent.kind == REF_TYPE_TEMPLATE;
    Type *type = generic ? &g->c->declarations.data[parent.id]->shape : type_at(g->c, parent.id);
    if (!generic && parent.id == TY_STRING && strcmp(spelling(g->c, expr->name), "FromCodePoint") == 0)
        return builtin(BI_CHR);
    if (!type)
        return (Reference){0};
    if (type->kind == TY_ENUM) {
        for (Id i = 0; i < type->variants.count; ++i) {
            if (type->variants.data[i].name == expr->name)
                return (Reference){generic ? REF_VARIANT_TEMPLATE : REF_VARIANT, parent.id, i};
        }
    } else if (type->kind == TY_RECORD) {
        TypeDeclaration *decl = generic ? g->c->declarations.data[parent.id] : type->declaration;
        Function *fn = find_method(decl, expr->name, false);
        if (fn && !fn->visible && !in_record_unit(g, decl))
            fail(g->c, expr->pos, "Private method %s", spelling(g->c, expr->name));
        if (fn)
            return (Reference){REF_ROUTINE, fn->index, generic ? NONE : parent.id};
    }
    return (Reference){0};
}

Reference reference(Generator *g, Expr *expr)
{
    if (expr->kind == EX_NAME)
        return name_reference(g, expr);
    if (expr->kind != EX_FIELD)
        return (Reference){0};

    const char *name = spelling(g->c, expr->name);
    if (expr->left->kind == EX_NAME) {
        if (strcmp(spelling(g->c, expr->left->name), "array") == 0) {
            if (strcmp(name, "CreateFilled") == 0) return builtin(BI_ARRAY_FILL);
            if (strcmp(name, "GenerateParallel") == 0) return builtin(BI_ARRAY_GENERATE_PARALLEL);
            if (strcmp(name, "Generate") == 0) return builtin(BI_ARRAY_GENERATE);
        }
        const Import *import = find_import(g->unit, expr->left->name);
        if (import) {
            switch (import->kind) {
            case UNIT_USER: return scoped(g, import->unit, expr->name, expr->pos);
            case UNIT_PROCESS:
                if (strcmp(name, "Arguments") == 0) return builtin(BI_ARGUMENTS);
                if (strcmp(name, "Platform") == 0) return builtin(BI_PLATFORM);
                break;
            case UNIT_FS:
                if (strcmp(name, "IoError") == 0)
                    return (Reference){REF_TYPE, type_at(g->c, g->c->read_result)->second, 0};
                if (strcmp(name, "ReadBytes") == 0) return builtin(BI_READ_BYTES);
                if (strcmp(name, "WriteBytes") == 0) return builtin(BI_WRITE_BYTES);
                if (strcmp(name, "ResolvePath") == 0) return builtin(BI_RESOLVE_PATH);
                if (strcmp(name, "ListDirectory") == 0) return builtin(BI_LIST_DIRECTORY);
                break;
            case UNIT_COLLECTIONS:
                if (strcmp(name, "Array_SliceCopy") == 0) return builtin(BI_ARRAY_SLICE);
                if (strcmp(name, "Dictionary_Lookup") == 0) return builtin(BI_DICT_LOOKUP);
                if (strcmp(name, "Dictionary_Remove") == 0) return builtin(BI_DICT_REMOVE);
                if (strcmp(name, "String_Hash") == 0) return builtin(BI_STRING_HASH);
                if (strcmp(name, "String_FromUtf8") == 0) return builtin(BI_STRING_FROM_UTF8);
                if (strcmp(name, "String_TryFromUtf8") == 0) return builtin(BI_STRING_TRY_FROM_UTF8);
                break;
            case UNIT_TEST_NATIVE:
                if (strcmp(name, "SliceBytes") == 0) return builtin(BI_ARRAY_SLICE);
                break;
            case UNIT_REFLECTION:
            case UNIT_MEMORY:
            case UNIT_RUNTIME:
            case UNIT_LAYOUT:
            case UNIT_CODEGEN:
                break;
            case UNIT_REFLECTION_NATIVE:
                if (strcmp(name, "GetRoutines") == 0) return builtin(BI_REFLECT_CATALOG);
                break;
            }
        }
    }

    Expr *base = expr->left;
    if (base->kind != EX_NAME && (base->kind != EX_FIELD || base->left->kind != EX_NAME))
        return (Reference){0};
    return type_member(g, reference(g, base), expr);
}
