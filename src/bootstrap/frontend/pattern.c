/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

static Expr *pattern_atom(Parser *p)
{
    Expr *expr;
    if (take(p, '(')) {
        expr = parse_expression(p);
        require(p, ')');
    } else if (take(p, '-')) {
        expr = expr_node(p, EX_UNARY);
        expr->op = '-';
        if (peek(p) != TOK_INT)
            fail(p->c, expr->pos, "Expected a signed integer pattern");
        expr->left = pattern_atom(p);
        if (expr->left->kind != EX_INT)
            fail(p->c, expr->pos, "Expected a signed integer pattern");
    } else if (word(p, "_")) {
        expr = expr_node(p, PAT_WILD);
        ++p->at;
    } else if (word(p, "const")) {
        expr = expr_node(p, PAT_BIND);
        ++p->at;
        expr->name = unqualified_name(p, "binding");
        require(p, ':');
        expr->binding_type = parse_type(p);
    } else if (peek(p) == TOK_NAME && !word(p, "true") && !word(p, "false")) {
        expr = expr_node(p, EX_NAME);
        expr->name = identifier(p);
        while (take(p, '.'))
            expr = parse_member(p, expr);
        if (take(p, '(')) {
            Expr *call = expr_node(p, EX_CALL);
            call->left = expr;
            if (!take(p, ')')) {
                do {
                    Argument part = {.name = NONE};
                    if (peek(p) == TOK_NAME && p->unit->tokens.data[p->at + 1].kind == TOK_ASSIGN) {
                        part.name = identifier(p);
                        require(p, TOK_ASSIGN);
                    }
                    part.value = parse_pattern(p);
                    PUSH(p->c, call->arguments, part);
                } while (take(p, ','));
                require(p, ')');
            }
            expr = call;
        }
    } else if (word(p, "true") || word(p, "false")) {
        expr = expr_node(p, EX_BOOL);
        expr->integer = take_word(p, "true");
        if (!expr->integer)
            ++p->at;
    } else if (peek(p) == TOK_TEXT || peek(p) == TOK_INT) {
        Token token = p->unit->tokens.data[p->at++];
        expr = expr_node(p, token.kind == TOK_INT ? EX_INT : EX_TEXT);
        expr->pos = (Position){p->unit, token.offset};
        expr->name = token.name;
        expr->integer = token.integer;
    } else {
        fail(p->c, position(p), "Expected a case pattern");
    }
    return expr;
}

Expr *parse_pattern(Parser *p)
{
    enter(p);
    Expr *left = pattern_atom(p);
    leave(p);
    return left;
}

static Expr *case_label(Parser *p)
{
    Expr *left = parse_pattern(p);
    if (peek(p) == TOK_RANGE) {
        Expr *range = expr_node(p, PAT_RANGE);
        ++p->at;
        range->left = left;
        range->right = parse_pattern(p);
        left = range;
    }
    return left;
}

Selection *parse_selection(Parser *p, bool values)
{
    Selection *selection = allocate(p->c, 1, sizeof(*selection));
    selection->subject = parse_expression(p);
    require_word(p, "of");
    while (take_word(p, "when")) {
        Arm arm = {0};
        do {
            Expr *test = case_label(p);
            PUSH(p->c, arm.patterns, test);
        } while (take(p, ','));
        if (take_word(p, "if"))
            arm.guard = parse_expression(p);
        require(p, ':');
        if (values) {
            arm.value = parse_expression(p);
            require(p, ';');
        } else {
            arm.body = parse_block(p, "end");
            if (arm.body->statements.count == 0)
                fail(p->c, position(p), "A case arm needs a statement");
        }
        PUSH(p->c, selection->arms, arm);
    }
    if (selection->arms.count == 0)
        fail(p->c, position(p), "Expected when");
    if (word(p, "else")) {
        selection->else_pos = position(p);
        ++p->at;
        if (values) {
            selection->otherwise = parse_expression(p);
            require(p, ';');
        } else {
            selection->default_body = parse_block(p, "end");
            if (selection->default_body->statements.count == 0)
                fail(p->c, position(p), "A case arm needs a statement");
        }
    }
    require_word(p, "end");
    require_word(p, "case");
    return selection;
}
