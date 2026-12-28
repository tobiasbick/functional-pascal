/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

#include <string.h>

static const char *const constraint_names[] = {
    [CONSTRAINT_PRINTABLE] = "Printable", [CONSTRAINT_EQUATABLE] = "Equatable",
    [CONSTRAINT_COMPARABLE] = "Comparable", [CONSTRAINT_NUMERIC] = "Numeric",
    [CONSTRAINT_ERROR] = "Error", [CONSTRAINT_INTEGRAL] = "Integral"
};

static bool builtin_constraint(Parser *p, Constraint *constraint)
{
    if (take_word(p, "operator")) {
        if (take(p, '+') || take(p, '-') || take(p, '*'))
            *constraint = CONSTRAINT_NUMERIC;
        else if (take(p, '=') || take(p, TOK_NE))
            *constraint = CONSTRAINT_EQUATABLE;
        else if (take(p, '<') || take(p, '>') || take(p, TOK_LE) || take(p, TOK_GE))
            *constraint = CONSTRAINT_COMPARABLE;
        else if (take_word(p, "div") || take_word(p, "mod") || take_word(p, "shl") ||
                 take_word(p, "shr") || take_word(p, "xor") || take_word(p, "or") || take_word(p, "and"))
            *constraint = CONSTRAINT_INTEGRAL;
        else
            fail(p->c, position(p), "Expected a supported operator requirement");
        return true;
    }
    for (size_t i = 1; i < sizeof constraint_names / sizeof constraint_names[0]; ++i) {
        if (take_word(p, constraint_names[i])) {
            *constraint = (Constraint)i;
            return true;
        }
    }
    return false;
}


static void skip_type(Parser *p);

static void skip_arguments(Parser *p)
{
    if (!take_word(p, "of"))
        return;
    if (take(p, '(')) {
        do {
            skip_type(p);
        } while (take(p, ','));
        require(p, ')');
    } else {
        skip_type(p);
    }
}

/* Move past one type expression without resolving its names. */
static void skip_type(Parser *p)
{
    enter(p);
    if (take_word(p, "array") || take_word(p, "option") || take_word(p, "cpointer")) {
        require_word(p, "of");
        skip_type(p);
    } else if (take_word(p, "dict")) {
        require_word(p, "of");
        skip_type(p);
        require_word(p, "to");
        skip_type(p);
    } else if (take_word(p, "result")) {
        require_word(p, "of");
        require(p, '(');
        skip_type(p);
        require(p, ',');
        skip_type(p);
        require(p, ')');
    } else if (word(p, "function") || word(p, "procedure")) {
        bool returns = take_word(p, "function");
        if (!returns)
            ++p->at;
        require(p, '(');
        for (unsigned depth = 1; depth;) {
            unsigned token = peek(p);
            if (token == TOK_EOF)
                fail(p->c, position(p), "Expected )");
            depth += token == '(';
            depth -= token == ')';
            ++p->at;
        }
        if (returns) {
            require(p, ':');
            skip_type(p);
        }
    } else {
        (void)identifier(p);
        if (take(p, '.'))
            (void)identifier(p);
        skip_arguments(p);
    }
    leave(p);
}

static Id named_type(Parser *p, bool allow_arguments, bool allow_opaque);

/* Read a constraint application such as `Iterators.Iterable of T`. */
static Id user_constraint(Parser *p)
{
    Position pos = position(p);
    Id application = named_type(p, true, false);
    const Type *type = type_at(p->c, application);
    if (!type || type->kind != TY_APPLICATION || type->declaration->shape.kind != TY_CONSTRAINT)
        fail(p->c, pos, "Expected a constraint, found a type");
    return application;
}

static void add_requirement(Parser *p, Type *param)
{
    Position pos = position(p);
    Constraint bound;
    if (builtin_constraint(p, &bound)) {
        unsigned bit = 1u << bound;
        if (param->explicit_bounds & bit)
            fail(p->c, pos, "Duplicate constraint %s. List each constraint only once.",
                 constraint_names[bound]);
        param->explicit_bounds |= bit;
        Constraint previous = (Constraint)param->first;
        if ((bound == CONSTRAINT_ERROR || previous == CONSTRAINT_ERROR) &&
            bound != previous && bound > CONSTRAINT_PRINTABLE && previous > CONSTRAINT_PRINTABLE)
            fail(p->c, position(p), "Incompatible built-in constraints");
        if (bound > previous)
            param->first = bound;
        return;
    }
    Id application = user_constraint(p);
    TypeDeclaration *decl = type_at(p->c, application)->declaration;
    for (Id i = 0; i < param->requirements.count; ++i)
        if (type_at(p->c, param->requirements.data[i])->declaration == decl)
            fail(p->c, pos, "Duplicate constraint %s. List each constraint only once.", spelling(p->c, decl->name));
    PUSH(p->c, param->requirements, application);
}

void where_clauses(Parser *p, TypeParameters *parameters, bool scan)
{
    while (take_word(p, "where")) {
        Position pos = position(p);
        Id name = identifier(p);
        Type *param = NULL;
        for (Id i = 0; i < parameters->items.count; ++i) {
            Type *candidate = type_at(p->c, parameters->items.data[i]);
            if (candidate->name == name)
                param = candidate;
        }
        if (!param)
            fail(p->c, pos, "Unknown type parameter in where clause: %s", spelling(p->c, name));
        if (!scan && (param->explicit_bounds || param->requirements.count))
            fail(p->c, pos, "Use one where clause per type parameter. Separate constraints with commas.");
        require(p, ':');
        do {
            Constraint bound;
            if (!scan)
                add_requirement(p, param);
            else if (!builtin_constraint(p, &bound))
                skip_type(p);
        } while (take(p, ','));
        if (p->routine)
            require(p, ';');
    }
}

/* Register names before resolving constraints in where clauses. */
static void read_type_parameters(Parser *p, TypeParameters *parameters, bool validate)
{
    if (parameters)
        parameters->parent = p->generic;
    if (!take_word(p, "of"))
        return;
    bool multiple = take(p, '(');
    Id count = 0;
    do {
        Position pos = position(p);
        Id name = validate ? unqualified_name(p, "type parameter") : identifier(p);
        if (parameters && lookup_type_parameter(p->c, parameters, name) != NONE)
            fail(p->c, pos, "Duplicate type parameter %s", spelling(p->c, name));
        if (parameters)
            PUSH(p->c, parameters->items, type_parameter(p->c, name, CONSTRAINT_ANY));
        if (peek(p) == ':')
            fail(p->c, position(p), "Move inline constraints to a where clause. Separate constraints with commas.");
        ++count;
    } while (multiple && take(p, ','));
    if (multiple) {
        if (count < 2)
            fail(p->c, position(p), "Expected at least two type parameters");
        require(p, ')');
    }
}

void scan_type_parameters(Parser *p, TypeParameters *parameters)
{
    read_type_parameters(p, parameters, false);
}

void parse_type_parameters(Parser *p, TypeParameters *parameters)
{
    read_type_parameters(p, parameters, true);
}

Id parse_constraint(Parser *p)
{
    return user_constraint(p);
}

void parse_parameters(Parser *p, Function *fn)
{
    require(p, '(');
    if (!take(p, ')')) {
        do {
            if (take(p, TOK_ELLIPSIS)) {
                if (!fn->parameters.count)
                    fail(p->c, position(p), "A variadic C signature needs at least one fixed parameter");
                fn->variadic = true;
                break;
            }
            Field field = {0};
            field.borrow = take_word(p, "var");
            if (field.borrow && fn->pure)
                fail(p->c, position(p), "A pure function cannot have a var parameter");
            Position pos = position(p);
            Id token = p->at;
            Function *routine = p->routine == fn ? fn : NULL;
            if (word(p, "Self")) {
                if ((!fn->instance && !fn->release) || fn->parameters.count)
                    fail(p->c, pos, "Self is only the first parameter of an instance method");
                if (field.borrow)
                    fail(p->c, pos, "Self cannot be a var parameter");
                field.name = identifier(p);
            } else {
                field.name = routine ? unqualified_name(p, "parameter") : declaration_name(p);
            }
            for (Id i = 0; i < fn->parameters.count; ++i)
                if (fn->parameters.data[i].name == field.name)
                    fail(p->c, pos, "Duplicate parameter %s", spelling(p->c, field.name));
            require(p, ':');
            bool escaping = take_word(p, "escaping");
            if (escaping && field.borrow)
                fail(p->c, position(p), "escaping requires a value parameter");
            field.type = parse_type(p);
            if (routine || escaping)
                PUSH(p->c, p->parameters, ((ParameterName){token, escaping ? field.type : NONE, routine}));
            PUSH(p->c, fn->parameters, field);
        } while (take(p, ';'));
        require(p, ')');
    }
}

static Id named_type(Parser *p, bool allow_arguments, bool allow_opaque)
{
    Position pos = position(p);
    Unit *unit = p->unit;
    Id qualifier = NONE;
    Id name = identifier(p);
    if (take(p, '.')) {
        qualifier = name;
        const Import *import = find_import(unit, qualifier);
        if (!import)
            fail(p->c, pos, "Unknown type namespace");
        name = identifier(p);
        if (import->kind == UNIT_FS && strcmp(spelling(p->c, name), "IoError") == 0)
            return type_at(p->c, p->c->read_result)->second;
        if (import->kind == UNIT_MEMORY && strcmp(spelling(p->c, name), "Address") == 0)
            return TY_ADDRESS;
        if (import->kind != UNIT_USER)
            fail(p->c, pos, "Unknown type namespace");
        unit = import->unit;
    } else {
        Id param = lookup_type_parameter(p->c, p->generic, name);
        if (param != NONE)
            return param;
        Id primitive = primitive_type(p->c, name);
        if (primitive != NONE && primitive != TY_VOID)
            return primitive;
    }

    TypeDeclaration *decl = find_type_declaration(p->c, unit, name);
    if (!decl) {
        if (qualifier != NONE)
            fail(p->c, pos, "Unknown type %s.%s", spelling(p->c, qualifier), spelling(p->c, name));
        fail(p->c, pos, "Unknown type %s", spelling(p->c, name));
    }
    if (unit != p->unit && !decl->visible)
        fail(p->c, pos, "Type %s is not public", spelling(p->c, name));
    if (decl->shape.kind == TY_OPAQUE && !allow_opaque)
        fail(p->c, pos, "An opaque C type can only appear as a cpointer target");
    VECTOR(Id) arguments = {0};
    if (allow_arguments && take_word(p, "of")) {
        if (take(p, '(')) {
            do {
                PUSH(p->c, arguments, parse_type(p));
            } while (take(p, ','));
            if (arguments.count < 2)
                fail(p->c, pos, "Parenthesized type applications require at least two arguments");
            require(p, ')');
        } else {
            PUSH(p->c, arguments, parse_type(p));
        }
    }
    if (arguments.count != decl->parameters.items.count)
        fail(p->c, pos, "Incorrect number of type arguments for %s", spelling(p->c, name));
    return applied_type(p->c, decl, arguments.data);
}

Id parse_cast_target(Parser *p)
{
    return named_type(p, false, false);
}

static Id parse_type_context(Parser *p, bool pointer_target);

/* Keep each use until all aliases in the unit have a definition. Data imports
   store only the address, so check the written target separately. */
static Id c_pointer(Parser *p, bool data)
{
    Position pos = position(p);
    Id target = parse_type_context(p, true);
    Id type = data ? target : compound(p->c, TY_CPOINTER, target, 0);
    PUSH(p->c, p->c_types, ((CTypeUse){type, pos, data}));
    return type;
}

void parse_external_data_type(Parser *p)
{
    if (!take_word(p, "cpointer"))
        fail(p->c, position(p), "An external constant needs a C data pointer type");
    require_word(p, "of");
    (void)c_pointer(p, true);
}

Id parse_type(Parser *p)
{
    return parse_type_context(p, false);
}

static Id parse_type_context(Parser *p, bool pointer_target)
{
    enter(p);
    Id result;
    if (take_word(p, "array")) {
        require_word(p, "of");
        result = compound(p->c, TY_ARRAY, parse_type(p), 0);
        Position length_pos = position(p);
        if (take_word(p, "length")) {
            (void)parse_additive(p);
            fail(p->c, length_pos, "The bootstrap compiler does not support fixed arrays");
        }
    } else if (take_word(p, "dict")) {
        require_word(p, "of");
        Id key = parse_type(p);
        require_word(p, "to");
        result = compound(p->c, TY_DICT, key, parse_type(p));
    } else if (take_word(p, "option")) {
        require_word(p, "of");
        result = compound(p->c, TY_OPTION, parse_type(p), 0);
    } else if (take_word(p, "cpointer")) {
        require_word(p, "of");
        result = c_pointer(p, false);
    } else if (take_word(p, "result")) {
        require_word(p, "of");
        require(p, '(');
        Id success = parse_type(p);
        require(p, ',');
        Id failure = parse_type(p);
        result = compound(p->c, TY_RESULT, success, failure);
        require(p, ')');
    } else if (word(p, "function") || word(p, "procedure") || pure_prefix(p)) {
        bool pure = take_word(p, "pure");
        bool returns = take_word(p, "function");
        if (!returns)
            ++p->at;
        Function fn = {.pure = pure};
        parse_parameters(p, &fn);
        if (fn.variadic && !pointer_target)
            fail(p->c, position(p), "Variadic callable types need cpointer of");
        if (returns) {
            require(p, ':');
            fn.result = parse_type(p);
        }
        result = signature(p->c, &fn);
    } else {
        result = named_type(p, true, pointer_target);
    }
    leave(p);
    return result;
}
