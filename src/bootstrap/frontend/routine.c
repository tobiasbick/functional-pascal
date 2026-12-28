/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

bool pure_prefix(Parser *p)
{
    if (!word(p, "pure") || p->at + 1 >= p->unit->tokens.count)
        return false;
    Parser next = *p;
    ++next.at;
    if (word(&next, "procedure"))
        fail(p->c, position(p), "Only functions can be declared pure");
    if (word(&next, "static"))
        fail(p->c, position(p), "Place pure after static and immediately before function");
    if (word(&next, "release"))
        fail(p->c, position(p), "A release procedure cannot be pure");
    return word(&next, "function");
}

static void routine_body(Parser *p, Function *fn, bool returns, bool lambda)
{
    const TypeParameters *old_scope = p->generic;
    Function *old_routine = p->routine;
    p->generic = &fn->generic;
    p->routine = fn;
    parse_parameters(p, fn);
    if (returns) {
        require(p, ':');
        fn->result = parse_type(p);
    }
    if (word(p, "external")) {
        if (lambda)
            fail(p->c, fn->pos, "Only top-level routines can be external");
        if (fn->pure)
            fail(p->c, fn->pos, "External C bindings cannot be declared pure");
        parse_external(p, fn);
        p->routine = old_routine;
        p->generic = old_scope;
        return;
    }
    if (!lambda) {
        require(p, ';');
        where_clauses(p, &fn->generic, false);
    }
    if (fn->variadic)
        fail(p->c, fn->pos, "Variadic declarations need an external C binding");
    while (!word(p, "begin")) {
        if (take_word(p, "requires")) {
            if (lambda || fn->ensures.count || fn->nested.count)
                fail(p->c, position(p), "Preconditions must precede postconditions and nested declarations");
            PUSH(p->c, fn->requires, ((Contract){parse_expression(p), NONE, NONE}));
            require(p, ';');
        } else if (take_word(p, "ensures")) {
            if (lambda || fn->nested.count)
                fail(p->c, position(p), "Postconditions must precede nested declarations");
            Parser scan = *p;
            Id returned = NONE;
            Id result_type = NONE;
            if (take(&scan, '(') && peek(&scan) == TOK_NAME) {
                Parser binding = scan;
                Id name = identifier(&scan);
                if (take(&scan, ':')) {
                    if (!returns)
                        fail(p->c, position(p), "A procedure has no return value to bind");
                    (void)unqualified_name(&binding, "binding");
                    *p = scan;
                    result_type = parse_type(p);
                    require(p, ')');
                    require(p, ':');
                    returned = name;
                }
            }
            PUSH(p->c, fn->ensures, ((Contract){parse_expression(p), returned, result_type}));
            require(p, ';');
        } else {
            Function *nested = parse_routine(p, NULL, false, false, false, 0);
            PUSH(p->c, fn->nested, nested);
        }
    }
    require_word(p, "begin");
    fn->body = parse_block(p, "end");
    require_word(p, "end");
    require_word(p, returns ? "function" : "procedure");
    if (!lambda)
        require(p, ';');
    p->routine = old_routine;
    p->generic = old_scope;
}

Function *parse_routine(Parser *p, TypeDeclaration *owner, bool visible, bool instance, bool release, uint32_t flags)
{
    enter(p);
    bool pure = pure_prefix(p);
    if (pure) {
        if (release)
            fail(p->c, position(p), "A release procedure cannot be pure");
        ++p->at;
    }
    Function *fn = allocate(p->c, 1, sizeof(*fn));
    *fn = (Function){.unit = p->unit, .pos = position(p), .owner = owner, .visible = visible,
                     .instance = instance, .release = release, .pure = pure, .parent = p->routine,
                     .runtime_flags = flags};
    bool returns = take_word(p, "function");
    if (!returns)
        require_word(p, "procedure");
    fn->name = owner ? declaration_name(p) : unqualified_name(p, "routine");
    if (release && word(p, "of"))
        fail(p->c, fn->pos, "Release procedures cannot declare type parameters");
    parse_type_parameters(p, &fn->generic);
    routine_body(p, fn, returns, false);
    if ((instance || release) && fn->parameters.count == 0)
        fail(p->c, fn->pos, "An instance method requires a receiver parameter");
    fn->index = p->c->routine_symbols.count;
    PUSH(p->c, p->c->routine_symbols, fn);
    leave(p);
    return fn;
}

Function *parse_lambda(Parser *p)
{
    enter(p);
    Function *fn = allocate(p->c, 1, sizeof(*fn));
    *fn = (Function){.unit = p->unit, .pos = position(p), .name = name_id(p->c, "<lambda>"),
                     .parent = p->routine};
    fn->generic.parent = p->generic;
    bool returns = take_word(p, "function");
    if (!returns)
        require_word(p, "procedure");
    routine_body(p, fn, returns, true);
    leave(p);
    return fn;
}
