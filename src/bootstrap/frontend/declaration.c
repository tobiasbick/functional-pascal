/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

#include <string.h>

static void declare_types(Parser *p)
{
    Parser scan = *p;
    while (!take(&scan, TOK_EOF)) {
        skip_annotations(&scan);
        bool visible = take_word(&scan, "public");
        if (word(&scan, "library")) {
            skip_library(&scan);
            continue;
        }
        if (!take_word(&scan, "type")) {
            if (peek(&scan) != TOK_EOF)
                ++scan.at;
            continue;
        }
        Position pos = position(&scan);
        Id name = unqualified_name(&scan, "type");
        TypeDeclaration *decl = allocate(p->c, 1, sizeof(*decl));
        *decl = (TypeDeclaration){.unit = p->unit, .pos = pos, .name = name, .visible = visible,
                                  .shape = {.unit = p->unit, .name = name}};
        scan_type_parameters(&scan, &decl->parameters);
        where_clauses(&scan, &decl->parameters, true);
        require(&scan, '=');
        /* Earlier declarations need the rules for constraints and opaque targets. */
        if (word(&scan, "constraint"))
            decl->shape.kind = TY_CONSTRAINT;
        else if (word(&scan, "opaque") || word(&scan, "union"))
            decl->shape.kind = TY_OPAQUE;
        decl->index = p->c->declarations.count;
        PUSH(p->c, p->c->declarations, decl);
        p->unit->declarations.end = p->c->declarations.count;
    }
}

static void require_unique_field(Parser *p, const Field *fields, Id count, Id name, Position pos)
{
    for (Id i = 0; i < count; ++i)
        if (fields[i].name == name)
            fail(p->c, pos, "Duplicate name %s", spelling(p->c, name));
}

static void require_unique_member(Parser *p, const TypeDeclaration *decl, Id name, Position pos)
{
    require_unique_field(p, decl->shape.fields.data, decl->shape.fields.count, name, pos);
    for (Id i = 0; i < decl->methods.count; ++i)
        if (decl->methods.data[i]->name == name)
            fail(p->c, pos, "Duplicate name %s", spelling(p->c, name));
}

static void record(Parser *p, TypeDeclaration *decl, const char *closing)
{
    Type *type = &decl->shape;
    type->kind = TY_RECORD;
    while (!take_word(p, "end")) {
        AnnotationList *marks = parse_annotations(p);
        bool visible = take_word(p, "public");
        bool static_method = take_word(p, "static");
        bool release = word(p, "release") && p->unit->tokens.data[p->at + 1].kind != ':';
        if (release) {
            if (static_method)
                fail(p->c, position(p), "A release procedure cannot be static");
            ++p->at;
        }
        if (static_method || release || pure_prefix(p) || word(p, "function") || word(p, "procedure")) {
            if (release && marks)
                fail(p->c, annotation_position(marks), "Release procedures do not support annotations");
            Function *fn = parse_routine(p, decl, visible, !static_method && !release, release, 0);
            if (marks && fn->generic.items.count)
                fail(p->c, annotation_position(marks), "Annotations require a non-generic method");
            fn->annotations = marks;
            if (release) {
                if (decl->release_routine)
                    fail(p->c, fn->pos, "Duplicate release routine");
                decl->release_routine = fn;
            } else {
                require_unique_member(p, decl, fn->name, fn->pos);
                PUSH(p->c, decl->methods, fn);
            }
        } else {
            Position pos = position(p);
            Field field = {.name = declaration_name(p), .visible = visible, .annotations = marks};
            require_unique_member(p, decl, field.name, pos);
            require(p, ':');
            field.type = parse_type(p);
            if (take(p, TOK_ASSIGN))
                field.initial = parse_expression(p);
            require(p, ';');
            PUSH(p->c, type->fields, field);
        }
    }
    require_word(p, closing);
}

/* Read `is C of T, D` after `record`. */
static void record_constraints(Parser *p, TypeDeclaration *decl)
{
    if (!take_word(p, "is"))
        return;
    do {
        Position pos = position(p);
        Id application = parse_constraint(p);
        TypeDeclaration *constraint = type_at(p->c, application)->declaration;
        for (Id i = 0; i < decl->constraints.count; ++i)
            if (type_at(p->c, decl->constraints.data[i])->declaration == constraint)
                fail(p->c, pos, "Duplicate constraint %s", spelling(p->c, constraint->name));
        PUSH(p->c, decl->constraints, application);
    } while (take(p, ','));
}

/* Read the method signatures of a constraint. Each receiver becomes the implicit type parameter
 * self, which a call binds to the type that satisfies the constraint.
 */
static void constraint_type(Parser *p, TypeDeclaration *decl)
{
    decl->self = type_parameter(p->c, name_id(p->c, "<Self>"), CONSTRAINT_ANY);
    Id receiver = applied_type(p->c, decl, decl->parameters.items.data);
    while (!take_word(p, "end")) {
        Position pos = position(p);
        bool instance = !take_word(p, "static");
        bool pure_method = pure_prefix(p);
        if (pure_method)
            ++p->at;
        if (!word(p, "function") && !word(p, "procedure"))
            fail(p->c, pos, "A constraint contains only method signatures");
        bool returns = take_word(p, "function");
        if (!returns)
            ++p->at;
        Function *fn = allocate(p->c, 1, sizeof(*fn));
        *fn = (Function){.unit = p->unit, .pos = pos, .owner = decl, .visible = true, .instance = instance,
                         .pure = pure_method, .index = NONE};
        fn->name = declaration_name(p);
        if (word(p, "of"))
            fail(p->c, position(p), "A constraint method cannot declare type parameters");
        for (Id i = 0; i < decl->methods.count; ++i)
            if (decl->methods.data[i]->name == fn->name)
                fail(p->c, pos, "Duplicate constraint method %s", spelling(p->c, fn->name));
        fn->generic.parent = p->generic;
        PUSH(p->c, fn->generic.items, decl->self);
        Function *outer = p->routine;
        p->routine = fn;
        parse_parameters(p, fn);
        if (returns) {
            require(p, ':');
            fn->result = parse_type(p);
        }
        p->routine = outer;
        require(p, ';');
        Field *self = fn->parameters.count ? &fn->parameters.data[0] : NULL;
        if (instance && (!self || self->borrow || strcmp(spelling(p->c, self->name), "Self") != 0 ||
                         self->type != receiver))
            fail(p->c, pos, "A constraint method needs Self: %s as its first parameter", spelling(p->c, decl->name));
        if (fn->result == receiver)
            fn->result = decl->self;
        for (Id i = 0; i < fn->parameters.count; ++i)
            if (fn->parameters.data[i].type == receiver)
                fn->parameters.data[i].type = decl->self;
        PUSH(p->c, decl->methods, fn);
    }
    require_word(p, "constraint");
}

static Id error_message(Parser *p)
{
    Token message = p->unit->tokens.data[p->at];
    if (message.kind != TOK_TEXT)
        fail(p->c, position(p), "Expected a string literal for the error message");
    if (!message.single_quoted)
        fail(p->c, position(p), "Error message must be a single quoted string literal");
    if (!p->c->strings.data[message.name].length)
        fail(p->c, position(p), "Error message cannot be empty");
    ++p->at;
    return message.name;
}

static void enumeration(Parser *p, Type *type)
{
    type->kind = TY_ENUM;
    int64_t ordinal = 0;
    bool has_explicit_ordinal = false, ordinal_exhausted = false;
    Position start = position(p);
    while (!take_word(p, "end")) {
        Position pos = position(p);
        Variant variant = {.name = declaration_name(p), .message = NONE};
        for (Id i = 0; i < type->variants.count; ++i)
            if (type->variants.data[i].name == variant.name)
                fail(p->c, pos, "Duplicate name %s", spelling(p->c, variant.name));
        if (take(p, '(')) {
            type->payload = true;
            do {
                Position field_pos = position(p);
                Field field = {.name = declaration_name(p), .visible = true};
                require_unique_field(p, variant.fields.data, variant.fields.count, field.name, field_pos);
                require(p, ':');
                field.type = parse_type(p);
                PUSH(p->c, variant.fields, field);
            } while (take(p, ';'));
            require(p, ')');
        }
        if (type->error) {
            if (take(p, '='))
                variant.message = error_message(p);
        } else {
            if (take(p, '=')) {
                has_explicit_ordinal = true;
                Token value = p->unit->tokens.data[p->at];
                if (value.kind != TOK_INT)
                    fail(p->c, position(p), "Expected an integer literal for the enum backing value");
                if (value.integer_overflow || value.integer > (uint64_t)INT64_MAX)
                    fail(p->c, position(p), "Integer literal is out of range");
                ordinal = (int64_t)value.integer;
                ++p->at;
            } else if (ordinal_exhausted) {
                fail(p->c, position(p), "Enum backing value out of range");
            }
            variant.ordinal = ordinal;
            ordinal_exhausted = ordinal == INT64_MAX;
            if (!ordinal_exhausted)
                ++ordinal;
        }
        require(p, ';');
        PUSH(p->c, type->variants, variant);
    }
    require_word(p, type->error ? "error" : "enum");
    if (type->payload && has_explicit_ordinal)
        fail(p->c, start, "An enum with payloads cannot specify backing values");
    if (has_explicit_ordinal)
        for (Id i = 0; i < type->variants.count; ++i)
            for (Id j = 0; j < i; ++j)
                if (type->variants.data[i].ordinal == type->variants.data[j].ordinal)
                    fail(p->c, start, "Duplicate enum backing value");
}

static void data_type(Parser *p, AnnotationList *marks)
{
    Id name = identifier(p);
    TypeDeclaration *decl = find_type_declaration(p->c, p->unit, name);
    decl->annotations = marks;
    parse_type_parameters(p, NULL);
    p->generic = &decl->parameters;
    where_clauses(p, &decl->parameters, false);
    require(p, '=');
    Type *type = &decl->shape;
    if (take_word(p, "annotation")) {
        if (decl->parameters.items.count)
            fail(p->c, decl->pos, "Only records, enums and errors may declare type parameters");
        parse_annotation_type(p, decl);
    } else if (take_word(p, "record")) {
        record_constraints(p, decl);
        record(p, decl, "record");
    } else if (take_word(p, "constraint")) {
        if (marks)
            fail(p->c, annotation_position(marks), "A constraint cannot have annotations");
        constraint_type(p, decl);
    } else if (take_word(p, "union")) {
        if (decl->parameters.items.count)
            fail(p->c, decl->pos, "A C union cannot have type parameters");
        record(p, decl, "union");
        if (decl->release_routine || decl->methods.count)
            fail(p->c, decl->pos, "The bootstrap compiler supports C union declarations as opaque types");
        type->fields.count = 0;
        type->kind = TY_OPAQUE;
    } else if (word(p, "enum") || word(p, "error")) {
        type->error = take_word(p, "error");
        if (!type->error)
            ++p->at;
        enumeration(p, type);
    } else {
        if (decl->parameters.items.count)
            fail(p->c, decl->pos, "Only records, enums and errors may declare type parameters");
        if (take_word(p, "opaque")) {
            if (marks)
                fail(p->c, annotation_position(marks), "An opaque C type cannot have annotations");
            type->kind = TY_OPAQUE;
        } else if (take_word(p, "distinct")) {
            type->kind = TY_DISTINCT;
            type->first = parse_type(p);
        } else {
            type->first = parse_type(p);
            if (take_word(p, "range")) {
                type->kind = TY_SUBRANGE;
                decl->range_low = parse_expression(p);
                require(p, TOK_RANGE);
                decl->range_high = parse_expression(p);
            } else {
                if (marks)
                    fail(p->c, annotation_position(marks), "Annotations require a type declaration with its own identity");
                type->kind = TY_ALIAS;
            }
        }
    }
    p->generic = NULL;
    require(p, ';');
}

void parse_declarations(Parser *p, bool program)
{
    p->unit->declarations.first = p->unit->declarations.end = p->c->declarations.count;
    p->unit->routines.first = p->unit->routines.end = p->c->routines.count;
    p->unit->globals.first = p->unit->globals.end = p->c->globals.count;
    declare_types(p);
    while (!word(p, "end") && !word(p, "begin")) {
        AnnotationList *marks = parse_annotations(p);
        if (program && word(p, "public"))
            fail(p->c, position(p), "Remove public. Programs cannot export declarations.");
        bool visible = take_word(p, "public");
        if (word(p, "library")) {
            if (marks)
                fail(p->c, annotation_position(marks), "Annotations require a type declaration, record member or routine");
            parse_library(p, visible);
        } else if (take_word(p, "type")) {
            data_type(p, marks);
        } else if (word(p, "function") || word(p, "procedure") || pure_prefix(p)) {
            uint32_t flags = runtime_annotation_flags(p, marks);
            PUSH(p->c, p->values, p->at + (word(p, "pure") ? 2 : 1));
            Function *fn = parse_routine(p, NULL, visible, false, false, flags);
            if (marks && fn->generic.items.count)
                fail(p->c, annotation_position(marks), "Annotations require a non-generic routine");
            if (fn->external && marks && !flags)
                fail(p->c, annotation_position(marks), "An annotated routine needs a body");
            fn->annotations = marks;
            PUSH(p->c, p->c->routines, fn);
            p->unit->routines.end = p->c->routines.count;
        } else if (word(p, "const") || word(p, "var")) {
            if (marks)
                fail(p->c, annotation_position(marks), "Annotations require a type declaration, record member or routine");
            PUSH(p->c, p->values, p->at + 1);
            parse_global(p, visible);
            /* A later C signature can resolve a subrange bound during parsing. */
            p->unit->globals.end = p->c->globals.count;
        } else {
            fail(p->c, marks ? annotation_position(marks) : position(p),
                 marks ? "Annotations require a type declaration, record member or routine" : "Expected a declaration");
        }
    }
    check_annotations(p);
}
