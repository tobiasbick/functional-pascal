/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#generics) */

#include "generics/inference.h"

#include <string.h>

Function *lexical_parent(Generator *g, Function *definition)
{
    if (!definition->parent)
        return NULL;
    for (Function *fn = g->fn; fn; fn = fn->parent)
        if (fn->definition == definition->parent)
            return fn;
    fail(g->c, definition->pos, "Missing enclosing routine");
}

static TypeBindings lexical_bindings(Generator *g, Function *definition, Function *parent)
{
    return inference_bindings(g->c, definition->owner ? definition->owner->parameters : (TypeParameters){0},
                              parent ? &parent->bindings : NULL);
}

static void bind_owner(Compiler *c, Function *definition, TypeBindings *bindings, Id type)
{
    if (!definition->owner || type == NONE)
        return;
    if (definition->owner->shape.kind == TY_CONSTRAINT) {
        /* A constraint method takes the constraint arguments that the receiver declares. */
        Id found = declared_constraint(c, type, definition->owner);
        if (found != NONE)
            for (Id i = 0; i < bindings->parameters.items.count; ++i)
                bindings->arguments[i] = type_at(c, found)->arguments[i];
        return;
    }
    Type *actual = type_at(c, type);
    if (actual && actual->declaration == definition->owner)
        for (Id i = 0; i < bindings->parameters.items.count; ++i)
            bindings->arguments[i] = actual->arguments[i];
}

static void add_capture(Compiler *c, Function *fn, Field field)
{
    field.initial = NULL;
    for (Id i = 0; i < fn->captures.count; ++i) {
        if (fn->captures.data[i].binding == field.binding) {
            fn->captures.data[i] = field;
            return;
        }
    }
    PUSH(c, fn->captures, field);
}

static void capture_parent(Compiler *c, Function *fn)
{
    if (!fn->parent)
        return;
    if (fn->captures.count == 0) {
        for (Id i = 0; i < fn->parent->captures.count; ++i) {
            Field field = fn->parent->captures.data[i];
            field.initial = NULL;
            PUSH(c, fn->captures, field);
        }
        for (Id i = 0; i < fn->parent->parameters.count; ++i) {
            Field field = fn->parent->parameters.data[i];
            field.initial = NULL;
            field.unavailable = field.borrow || owned_type(c, field.type);
            field.borrow = false;
            PUSH(c, fn->captures, field);
        }
        return;
    }
    for (Id i = 0; i < fn->parent->captures.count; ++i)
        add_capture(c, fn, fn->parent->captures.data[i]);
    for (Id i = 0; i < fn->parent->parameters.count; ++i) {
        Field field = fn->parent->parameters.data[i];
        field.unavailable = field.borrow || owned_type(c, field.type);
        field.borrow = false;
        add_capture(c, fn, field);
    }
}

static bool same_bindings(const TypeBindings *a, const TypeBindings *b)
{
    Id count = a->parameters.items.count;
    return count == b->parameters.items.count &&
           (!count || memcmp(a->arguments, b->arguments, count * sizeof(Id)) == 0);
}

static Id resolve_callable(Compiler *c, Function *fn, const TypeBindings *bindings)
{
    Function shape = {.result = resolve_type(c, fn->result, bindings, fn->pos)};
    for (Id i = 0; i < fn->parameters.count; ++i) {
        Field field = fn->parameters.data[i];
        field.type = resolve_type(c, field.type, bindings, fn->pos);
        field.resource = owned_type(c, field.type);
        PUSH(c, shape.parameters, field);
    }
    return signature(c, &shape);
}

Id lambda_type(Generator *g, Function *definition)
{
    return resolve_callable(g->c, definition, generator_bindings(g));
}

static Function *new_instance(Generator *g, Function *definition, Function *parent,
                              const TypeBindings *bindings, bool checking)
{
    Compiler *c = g->c;
    Function *fn = allocate(c, 1, sizeof(*fn));
    *fn = *definition;
    fn->definition = definition;
    fn->parent = parent;
    fn->checking = checking;
    fn->index = NONE;
    fn->specialization_depth = (definition->generic.items.count ||
                                (definition->owner && definition->owner->parameters.items.count))
                               ? g->fn->specialization_depth + 1 : g->fn->specialization_depth;
    if (!checking && fn->specialization_depth > 64)
        fail(c, definition->pos, "Generic routine instantiation depth limit exceeded");
    fn->method_bindings = *bindings->parent;
    fn->bindings = *bindings;
    fn->bindings.parent = &fn->method_bindings;
    fn->result = resolve_type(c, definition->result, &fn->bindings, definition->pos);
    fn->parameters.data = NULL;
    fn->parameters.count = fn->parameters.capacity = 0;
    for (Id i = 0; i < definition->parameters.count; ++i) {
        Field field = definition->parameters.data[i];
        field.type = resolve_type(c, field.type, &fn->bindings, definition->pos);
        field.resource = owned_type(c, field.type);
        if (field.resource && field.borrow)
            fail(c, definition->pos, "A resource cannot be passed as var");
        field.binding = c->binding_count++;
        PUSH(c, fn->parameters, field);
    }
    if (definition->owner && definition->owner->shape.kind != TY_CONSTRAINT) {
        TypeDeclaration *owner = definition->owner;
        Id shape = applied_type(c, owner, owner->parameters.items.data);
        Id owner_type = resolve_type(c, shape, &fn->bindings, definition->pos);
        if (fn->release && (fn->parameters.count != 1 || fn->result != TY_VOID))
            fail(c, fn->pos, "Release procedure requires a single value parameter of its record type");
        if ((fn->instance || fn->release) && (fn->parameters.count == 0 ||
            fn->parameters.data[0].type != owner_type ||
            fn->parameters.data[0].borrow || strcmp(spelling(c, fn->parameters.data[0].name), "Self") != 0))
            fail(c, fn->pos, "A method receiver must be Self with the enclosing record type");
    }
    return fn;
}

Function *register_routine(Generator *g, Function *definition, Function *parent,
                           const TypeBindings *bindings, bool checking)
{
    Compiler *c = g->c;
    for (Function *fn = definition->next_instance; fn; fn = fn->next_instance) {
        if (fn->checking == checking && fn->parent == parent &&
            same_bindings(&fn->method_bindings, bindings->parent) && same_bindings(&fn->bindings, bindings))
            return fn;
    }
    Function *fn = new_instance(g, definition, parent, bindings, checking);
    capture_parent(c, fn);
    fn->index = function_add(c, fn);
    fn->next_instance = definition->next_instance;
    definition->next_instance = fn;
    return fn;
}

Function *register_unit_routine(Generator *g, Function *definition)
{
    const TypeBindings outer = {0};
    const TypeBindings bindings = {.parent = &outer};
    return register_routine(g, definition, NULL, &bindings, g->fn->checking);
}

Function *specialize(Generator *g, Function *definition, Expr *call, Expr *receiver,
                     Id owner_type, Id expected, bool callable, bool probe)
{
    Compiler *c = g->c;
    Function *parent = lexical_parent(g, definition);
    TypeBindings owner = lexical_bindings(g, definition, parent);
    TypeBindings local = inference_bindings(c, definition->generic, &owner);
    bind_owner(c, definition, &owner, owner_type);
    if (definition->owner && definition->owner->shape.kind == TY_CONSTRAINT)
        local.arguments[0] = owner_type;

    if (local.parameters.items.count || owner.parameters.items.count) {
        Position pos = call->pos;
        if (callable) {
            Type *type = type_at(c, expected);
            if (!type || type->kind != TY_CALL) {
                if (probe)
                    return NULL;
                fail(c, pos, "A generic routine value needs an expected callable type");
            }
            infer_context(g, &local, resolve_callable(c, definition, owner.parent), expected, pos);
        } else {
            const TypeBindings *outer = owner.parent;
            infer_context(g, &local, resolve_type(c, definition->result, outer, pos), expected, pos);
            if (receiver) {
                Id first = resolve_type(c, definition->parameters.data[0].type, outer, pos);
                infer_type(c, &local, first, owner_type, pos);
            }
            infer_arguments(g, &local, call, definition->parameters.data, definition->parameters.count,
                            receiver ? 1 : 0);
        }
        if (!complete_inference(c, &owner, pos, probe) || !complete_inference(c, &local, pos, probe))
            return NULL;
    }
    return register_routine(g, definition, parent, &local, g->fn->checking);
}

Function *specialize_lambda(Generator *g, Function *definition)
{
    TypeBindings outer = lexical_bindings(g, definition, g->fn);
    outer.parent = generator_bindings(g);
    TypeBindings local = inference_bindings(g->c, definition->generic, &outer);
    Function *fn = new_instance(g, definition, g->fn, &local, g->fn->checking);
    fn->trim_captures = g->fn->parallel_node || g->fn->trim_captures;
    uint32_t names_gen = 0;
    uint32_t *names = fn->trim_captures && definition->nested.count
        ? nested_capture_names(g, definition, &names_gen) : NULL;
    for (Id i = 0; i < g->locals.count; ++i) {
        Local source = g->locals.data[i];
        if (names && source.graph_input && names[source.name] != names_gen)
            continue;
        Field capture = {.name = source.name, .type = source.slot.type, .binding = source.binding,
                         .constant = source.constant, .graph_input = source.graph_input,
                         .unavailable = source.unavailable || source.mutable || owned_type(g->c, source.slot.type) ||
                                        (fn->trim_captures && source.borrow)};
        add_capture(g->c, fn, capture);
    }
    fn->index = function_add(g->c, fn);
    if (fn->checking || fn->trim_captures)
        compile_routine(g->c, fn);
    return fn;
}

void check_routine(Generator *g, Function *definition, Function *parent, Id owner_type)
{
    TypeBindings owner = lexical_bindings(g, definition, parent);
    TypeBindings local = inference_bindings(g->c, definition->generic, &owner);
    bind_owner(g->c, definition, &owner, owner_type);
    for (Id i = 0; i < local.parameters.items.count; ++i)
        local.arguments[i] = local.parameters.items.data[i];
    Function *fn = register_routine(g, definition, parent, &local, true);
    if (fn->code.count == 0)
        compile_routine(g->c, fn);
}
