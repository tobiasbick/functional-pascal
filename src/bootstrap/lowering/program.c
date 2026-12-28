/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "analysis/analysis.h"
#include "generics/inference.h"

static void globals(Compiler *c)
{
    for (Id i = 0; i < c->globals.count; ++i) {
        Global *global = c->globals.data[i];
        Function *fn = allocate(c, 1, sizeof(*fn));
        fn->unit = global->unit;
        fn->name = name_id(c, "<initializer>");
        Generator g = {.c = c, .unit = global->unit, .fn = fn};
        Value init = global->external ? load_constant(&g, global->type, 0)
                                      : evaluate(&g, global->expression, global->type);
        if (init.type == TY_VOID || owned_type(c, init.type))
            fail(c, (Position){global->unit, global->name_offset},
                 "Global initializer needs a non-resource value");
        EMIT(&g, RETURN, init.reg, 0, 0, 0);
        fn->result = global->type = init.type;
        global->initializer = function_add(c, fn);
    }
}

static void initialize_declarations(Compiler *c)
{
    for (Id i = 0; i < c->declarations.count; ++i) {
        TypeDeclaration *decl = c->declarations.data[i];
        if (decl->shape.kind == TY_CONSTRAINT)
            continue;
        Id shape = applied_type(c, decl, decl->parameters.items.data);
        Id resolved = resolve_type(c, shape, NULL, decl->pos);
        if (!finite_type(c, resolved))
            fail(c, decl->pos, "Recursive type %s has no finite value. Add a base variant or an optional child.",
                 spelling(c, decl->name));
    }
    for (Id i = 0; i < c->globals.count; ++i) {
        Global *g = c->globals.data[i];
        if (!g->external)
            g->type = resolve_type(c, g->type, NULL, g->expression->pos);
    }
}

static void check_defaults(Compiler *c, Type *layout)
{
    TypeDeclaration *decl = layout->declaration;
    TypeBindings *scope = allocate(c, 1, sizeof(*scope));
    *scope = (TypeBindings){.parameters = decl->parameters, .arguments = layout->arguments};
    Function *fn = allocate(c, 1, sizeof(*fn));
    fn->checking = true;
    Generator g = {.c = c, .unit = decl->unit, .fn = fn, .type_bindings = scope};
    for (Id i = 0; i < layout->fields.count; ++i) {
        Field field = layout->fields.data[i];
        if (field.initial)
            (void)evaluate(&g, field.initial, field.type);
    }
}

static void compile_instances(Generator *g)
{
    Compiler *c = g->c;
    Id next_type = 0, next_function = 0;
    while (next_type < c->types.count || next_function < c->functions.count) {
        if (next_type < c->types.count) {
            Type *layout = c->types.data[next_type++];
            TypeDeclaration *decl = layout->declaration;
            if (decl && decl->release_routine) {
                TypeBindings owner = {.parameters = decl->parameters, .arguments = layout->arguments};
                TypeBindings bindings = {.parent = &owner};
                Function *release = register_routine(g, decl->release_routine, NULL, &bindings, false);
                layout->release = release->index + 1;
            }
        } else {
            Function *fn = c->functions.data[next_function++];
            if (fn->code.count == 0 && !fn->deferred)
                compile_routine(c, fn);
        }
    }
}

void compile_functions(Compiler *c)
{
    initialize_declarations(c);
    check_constraint_clauses(c);
    Function root = {0};
    Generator g = {.c = c, .fn = &root};

    for (Id i = 0; i < c->routines.count; ++i) {
        Function *fn = c->routines.data[i];
        if (!fn->generic.items.count)
            register_unit_routine(&g, fn);
    }
    globals(c);
    for (Id i = 0; i < c->routines.count; ++i) {
        Function *fn = c->routines.data[i];
        if (fn->generic.items.count)
            check_routine(&g, fn, NULL, NONE);
    }
    for (Id i = 0; i < c->declarations.count; ++i) {
        TypeDeclaration *decl = c->declarations.data[i];
        /* Annotation types are compile-time checks and have no runtime layout. */
        if (decl->annotation || decl->shape.kind != TY_RECORD)
            continue;
        Id shape = applied_type(c, decl, decl->parameters.items.data);
        Id owner = resolve_type(c, shape, NULL, decl->pos);
        check_defaults(c, type_at(c, owner));
        for (Id j = 0; j < decl->methods.count; ++j)
            check_routine(&g, decl->methods.data[j], NULL, owner);
        if (decl->release_routine)
            check_routine(&g, decl->release_routine, NULL, owner);
    }
    compile_instances(&g);
    finish_reflection(c);
    check_effects(c);
    verify_returns(c, c->checked_routines.data, c->checked_routines.count);
    verify_returns(c, c->functions.data, c->functions.count);
}
