/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

typedef AnnotationMark Mark;

static void skip_group(Parser *p)
{
    unsigned depth = 1;
    while (depth > 0) {
        unsigned kind = peek(p);
        if (kind == TOK_EOF)
            fail(p->c, position(p), "Expected ')'");
        if (kind == '(')
            ++depth;
        else if (kind == ')')
            --depth;
        ++p->at;
    }
}

void skip_annotations(Parser *p)
{
    while (peek(p) == '@' && p->at + 1 < p->unit->tokens.count &&
           p->unit->tokens.data[p->at + 1].kind == TOK_NAME) {
        ++p->at;
        ++p->at;
        if (take(p, '.')) {
            (void)identifier(p);
            if (peek(p) == '.')
                fail(p->c, position(p), "Expected an annotation name");
        }
        if (take(p, '('))
            skip_group(p);
    }
}

static void parse_arguments(Parser *p, Mark *mark)
{
    if (peek(p) != '(')
        return;
    mark->argument_start = position(p).offset;
    require(p, '(');
    if (peek(p) == ')')
        fail(p->c, position(p), "Omit parentheses for an annotation without arguments.");
    while (peek(p) != ')') {
        Argument arg = {.name = NONE};
        if (peek(p) == TOK_NAME && p->at + 1 < p->unit->tokens.count) {
            unsigned next = p->unit->tokens.data[p->at + 1].kind;
            if (next == '=')
                fail(p->c, position(p), "Use ':=' for named annotation arguments.");
            if (next == TOK_ASSIGN) {
                arg.name = identifier(p);
                require(p, next);
            }
        }
        arg.borrow = take_word(p, "var");
        arg.value = parse_expression(p);
        PUSH(p->c, mark->arguments, arg);
        if (!take(p, ','))
            break;
        if (peek(p) == ')')
            fail(p->c, position(p), "Expected an annotation argument");
    }
    mark->argument_end = position(p).offset + 1;
    require(p, ')');
}

static Expr *annotation_name(Parser *p)
{
    Expr *name = expr_node(p, EX_NAME);
    name->name = identifier(p);
    if (take(p, '.')) {
        name = parse_member(p, name);
        if (peek(p) == '.')
            fail(p->c, position(p), "Expected an annotation name");
    }
    return name;
}

Position annotation_position(const AnnotationList *list)
{
    return list->pos;
}

struct AnnotationList *parse_annotations(Parser *p)
{
    if (peek(p) != '@')
        return NULL;
    AnnotationList *list = allocate(p->c, 1, sizeof(*list));
    list->pos = position(p);
    while (peek(p) == '@') {
        Mark mark = {.pos = position(p)};
        require(p, '@');
        mark.name = annotation_name(p);
        parse_arguments(p, &mark);
        PUSH(p->c, list->items, mark);
    }
    return list;
}

void check_annotation_literal(Parser *p, const Expr *expr, Id type)
{
    if (type == TY_INT) {
        const Expr *number = expr;
        bool negative = expr->kind == EX_UNARY && expr->op == '-' && expr->left;
        if (negative)
            number = expr->left;
        if (number->kind == EX_INT) {
            uint64_t limit = (uint64_t)INT64_MAX + (negative ? 1u : 0u);
            if (number->integer > limit)
                fail(p->c, number->pos, "Annotation integer is outside the int64 range");
            return;
        }
    } else if ((type == TY_STRING && expr->kind == EX_TEXT) || (type == TY_BOOL && expr->kind == EX_BOOL)) {
        return;
    }
    fail(p->c, expr->pos, "Expected an annotation literal of the declared type");
}

void parse_annotation_type(Parser *p, TypeDeclaration *decl)
{
    decl->annotation = true;
    decl->shape.kind = TY_RECORD;
    while (!word(p, "end")) {
        if (peek(p) == TOK_EOF)
            fail(p->c, position(p), "Expected end");
        if (peek(p) == '@' || word(p, "public") || word(p, "static") || word(p, "release") ||
            pure_prefix(p) || word(p, "function") || word(p, "procedure") || word(p, "const") ||
            word(p, "var") || word(p, "type"))
            fail(p->c, position(p), "An annotation contains only fields");
        Field field = {.name = declaration_name(p), .visible = true};
        for (Id i = 0; i < decl->shape.fields.count; ++i)
            if (decl->shape.fields.data[i].name == field.name)
                fail(p->c, position(p), "Duplicate annotation element %s", spelling(p->c, field.name));
        require(p, ':');
        Position type_pos = position(p);
        field.type = parse_type(p);
        if (field.type != TY_STRING && field.type != TY_BOOL && field.type != TY_INT)
            fail(p->c, type_pos, "Annotation elements require string, boolean or int64");
        if (take(p, TOK_ASSIGN)) {
            field.initial = parse_expression(p);
            check_annotation_literal(p, field.initial, field.type);
        }
        require(p, ';');
        PUSH(p->c, decl->shape.fields, field);
    }
    require_word(p, "end");
    require_word(p, "annotation");
}
