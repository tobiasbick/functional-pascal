/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#reflection) */

#include "reflection.h"

#include <string.h>

Id reflection_member(Generator *g, Id receiver, const char *name)
{
    bool single = strcmp(name, "GetAnnotation") == 0;
    bool many = strcmp(name, "GetAnnotations") == 0;
    bool callable = strcmp(name, "AsCallable") == 0;
    if (!single && !many && !callable)
        return NONE;
    Type *type = type_at(g->c, receiver);
    if (!type || type->kind != TY_RECORD || !type->unit || type->unit->import_name == NONE ||
        strcmp(spelling(g->c, type->unit->import_name), "Std.Reflection") != 0)
        return NONE;
    const char *descriptor = spelling(g->c, type->name);
    if (strcmp(descriptor, "RoutineInfo") == 0)
        return callable ? BI_REFLECT_CALLABLE : single ? BI_REFLECT_ONE : BI_REFLECT_MANY;
    if (!callable && (strcmp(descriptor, "TypeInfo") == 0 || strcmp(descriptor, "FieldInfo") == 0 ||
                      strcmp(descriptor, "MethodInfo") == 0))
        return single ? BI_REFLECT_ONE : BI_REFLECT_MANY;
    return NONE;
}

static Id lookup_type(Generator *g, Expr *expr, Id operation, bool probe)
{
    if (operation == BI_REFLECT_CATALOG) {
        if (expr->arguments.count != 0 && !probe)
            fail(g->c, expr->pos, "GetRoutines takes no arguments");
        return reflection_layout(g->c, "RoutineInfo", expr->pos);
    }
    if (expr->arguments.count == 1) {
        Argument arg = expr->arguments.data[0];
        Id label = name_id(g->c, operation == BI_REFLECT_CALLABLE ? "Signature" : "Annotation");
        Id key = reflection_literal_type(g, arg.value);
        Type *layout = type_at(g->c, key);
        if (!arg.borrow && (arg.name == NONE || arg.name == label) && layout && (operation == BI_REFLECT_CALLABLE ?
            layout->kind == TY_CALL : (layout->declaration && layout->declaration->annotation)))
            return key;
    }
    if (probe)
        return NONE;
    fail(g->c, expr->pos, operation == BI_REFLECT_CALLABLE ? "AsCallable requires a callable type literal" :
         "Annotation lookup requires an annotation type literal");
}

static bool array_result(Id operation)
{
    return operation == BI_REFLECT_MANY || operation == BI_REFLECT_CATALOG;
}

Id reflection_call_type(Generator *g, Expr *expr, Id operation, bool probe)
{
    Id type = lookup_type(g, expr, operation, probe);
    return type == NONE ? NONE : compound(g->c, array_result(operation) ? TY_ARRAY : TY_OPTION, type, 0);
}

static Function *reserve_lookup(Generator *g, Id operation, Id type, Id result, Position pos)
{
    Compiler *c = g->c;
    for (Id i = 0; i < c->reflection_helpers.count; ++i) {
        ReflectionHelper helper = c->reflection_helpers.data[i];
        if (helper.operation == operation && helper.type == type)
            return helper.fn;
    }
    Function *fn = allocate(c, 1, sizeof(*fn));
    *fn = (Function){.unit = g->unit, .name = name_id(c, "$reflection"), .result = result,
                     .pos = pos, .deferred = true};
    if (operation != BI_REFLECT_CATALOG)
        PUSH(c, fn->parameters, ((Field){.type = TY_INT}));
    fn->index = function_add(c, fn);
    PUSH(c, c->reflection_helpers, ((ReflectionHelper){operation, type, fn}));
    return fn;
}

Value reflection_call(Generator *g, Expr *expr, Id operation, Expr *receiver)
{
    Id key = lookup_type(g, expr, operation, false);
    Id result = compound(g->c, array_result(operation) ? TY_ARRAY : TY_OPTION, key, 0);
    Value site = {TY_INT, 0};
    if (receiver) {
        Value desc = evaluate(g, receiver, NONE);
        Type *layout = type_at(g->c, desc.type);
        Id count = layout->fields.count;
        if (!count || layout->fields.data[count - 1].name != name_id(g->c, "Site") ||
            layout->fields.data[count - 1].type != TY_INT)
            fail(g->c, receiver->pos, "Invalid Std.Reflection descriptor layout");
        site = extract_field(g, desc, count - 1, TY_INT, receiver->pos);
    }
    if (g->fn->checking)
        return array_result(operation) ? reflection_aggregate(g, result, NULL, 0) :
               reflection_option(g, result, (Value){key, NONE});
    Function *helper = reserve_lookup(g, operation, key, result, expr->pos);
    Value dest = slot(g, result);
    EMIT(g, CALL, dest.reg, helper->index, site.reg, receiver ? 1 : 0);
    return dest;
}

static Id site_branch(Generator *g, Id site)
{
    Value expected = load_constant(g, TY_INT, site);
    Value match = slot(g, TY_BOOL);
    EMIT(g, COMPARE, match.reg, 0, expected.reg, 0);
    Id branch = pc(g);
    branch_to(g, match, branch + 1, NONE);
    return branch;
}

static Value annotation_record(Generator *g, Id type, const AnnotationMark *mark)
{
    const Type *layout = type_at(g->c, type);
    ReflectionValues values = {0};
    for (Id i = 0; i < layout->fields.count; ++i) {
        Field field = layout->fields.data[i];
        Expr *source = field.initial;
        for (Id j = 0; j < mark->arguments.count; ++j) {
            Argument arg = mark->arguments.data[j];
            if (arg.name == field.name || (i == 0 && arg.name == NONE))
                source = arg.value;
        }
        if (!source)
            fail(g->c, mark->pos, "Missing retained annotation value");
        PUSH(g->c, values, evaluate(g, source, field.type));
    }
    return reflection_aggregate(g, type, values.data, values.count);
}

static void finish_annotations(Generator *g, Id key, bool many)
{
    TypeDeclaration *decl = type_at(g->c, key)->declaration;
    Id result = g->fn->result;
    for (Id i = 0; i < g->c->annotation_sites.count; ++i) {
        const AnnotationList *list = g->c->annotation_sites.data[i];
        ReflectionValues values = {0};
        Id branch = NONE;
        for (Id j = 0; j < list->items.count; ++j) {
            const AnnotationMark *mark = &list->items.data[j];
            if (mark->retained != decl)
                continue;
            if (branch == NONE)
                branch = site_branch(g, list->site);
            PUSH(g->c, values, annotation_record(g, key, mark));
            if (!many)
                break;
        }
        if (branch != NONE) {
            Value found = many ? reflection_aggregate(g, result, values.data, values.count) :
                          reflection_option(g, result, values.data[0]);
            EMIT(g, RETURN, found.reg, 0, 0, 0);
            patch(g, branch, 2, pc(g));
        }
    }
    Value empty = many ? reflection_aggregate(g, result, NULL, 0) : reflection_option(g, result, (Value){key, NONE});
    EMIT(g, RETURN, empty.reg, 0, 0, 0);
}

static bool reflected_routine(const Function *fn)
{
    return fn->definition && !fn->owner && !fn->parent && fn->annotations && fn->annotations->site;
}

static void finish_callables(Generator *g, Id signature_type)
{
    for (Id i = 0; i < g->c->functions.count; ++i) {
        Function *fn = g->c->functions.data[i];
        if (canonical_type(g->c, fn->type) == canonical_type(g->c, signature_type) && reflected_routine(fn)) {
            Id branch = site_branch(g, fn->annotations->site);
            Value found = reflection_option(g, g->fn->result, make_closure(g, fn, fn->pos));
            EMIT(g, RETURN, found.reg, 0, 0, 0);
            patch(g, branch, 2, pc(g));
        }
    }
    Value empty = reflection_option(g, g->fn->result, (Value){signature_type, NONE});
    EMIT(g, RETURN, empty.reg, 0, 0, 0);
}

static Value source_info(Generator *g, Id type, Position pos)
{
    size_t line, column;
    source_coordinates(pos, &line, &column);
    Value values[] = {load_constant(g, TY_STRING, name_id(g->c, pos.unit->path)),
        load_constant(g, TY_INT, line), load_constant(g, TY_INT, column)};
    return reflection_aggregate(g, type, values, 3);
}

static Function *binding_wrapper(Compiler *c, const AnnotationMark *mark)
{
    for (Function *fn = mark->wrapper ? mark->wrapper->next_instance : NULL; fn; fn = fn->next_instance) {
        if (!fn->checking)
            return fn;
    }
    fail(c, mark->pos, "Missing reflected argument binding");
}

static Value binding_info(Generator *g, Id type, Id source_type, const AnnotationMark *mark)
{
    Compiler *c = g->c;
    Id key = resolve_type(c, applied_type(c, mark->retained, NULL), NULL, mark->pos);
    Id text = intern(c, (const char *)mark->pos.unit->source + mark->argument_start,
                     mark->argument_end - mark->argument_start);
    Value values[] = {load_constant(g, TY_INT, key), load_constant(g, TY_STRING, text),
        source_info(g, source_type, mark->pos), make_closure(g, binding_wrapper(c, mark), mark->pos)};
    return reflection_aggregate(g, type, values, 4);
}

static void finish_catalog(Generator *g, Id routine_type)
{
    Compiler *c = g->c;
    Id place = reflection_layout(c, "SourceInfo", g->fn->pos);
    Id binding = reflection_layout(c, "Binding", g->fn->pos);
    Id bindings_type = compound(c, TY_ARRAY, binding, 0);
    ReflectionValues routines = {0};
    for (Id i = 0; i < c->functions.count; ++i) {
        Function *fn = c->functions.data[i];
        if (!reflected_routine(fn))
            continue;
        const AnnotationList *list = fn->annotations;
        ReflectionValues bindings = {0};
        for (Id j = 0; j < list->items.count; ++j) {
            const AnnotationMark *mark = &list->items.data[j];
            if (mark->retained && mark->wrapper)
                PUSH(c, bindings, binding_info(g, binding, place, mark));
        }
        Value values[] = {load_constant(g, TY_STRING, reflection_name(c, fn->unit, fn->name)),
            load_constant(g, TY_INT, fn->type), source_info(g, place, list->pos),
            reflection_aggregate(g, bindings_type, bindings.data, bindings.count),
            load_constant(g, TY_INT, list->site)};
        PUSH(c, routines, reflection_aggregate(g, routine_type, values, 5));
    }
    Value catalog = reflection_aggregate(g, g->fn->result, routines.data, routines.count);
    EMIT(g, RETURN, catalog.reg, 0, 0, 0);
}

void finish_reflection(Compiler *c)
{
    for (Id i = 0; i < c->reflection_helpers.count; ++i) {
        ReflectionHelper helper = c->reflection_helpers.data[i];
        Generator g = {.c = c, .unit = helper.fn->unit, .fn = helper.fn};
        if (helper.operation == BI_REFLECT_CATALOG) {
            finish_catalog(&g, helper.type);
        } else {
            reg(&g, TY_INT, FPAS_ROLE_VALUE);
            if (helper.operation == BI_REFLECT_CALLABLE)
                finish_callables(&g, helper.type);
            else
                finish_annotations(&g, helper.type, helper.operation == BI_REFLECT_MANY);
        }
    }
}
