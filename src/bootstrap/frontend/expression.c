/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

static Expr *expression(Parser *p, unsigned minimum);

Expr *expr_node(Parser *p, unsigned kind)
{
    Expr *expr = allocate(p->c, 1, sizeof(*expr));
    expr->kind = kind;
    expr->pos = position(p);
    expr->name = NONE;
    return expr;
}

Expr *parse_member(Parser *p, Expr *base)
{
    Expr *expr = expr_node(p, EX_FIELD);
    expr->left = base;
    expr->name = identifier(p);
    return expr;
}

/* Parse one if expression. The caller consumed its opening if or elsif at pos. */
static Expr *conditional_expression(Parser *p, Position pos)
{
    enter(p);
    Expr *expr = expr_node(p, EX_IF);
    expr->pos = pos;
    expr->left = parse_expression(p);
    require_word(p, "then");
    expr->right = parse_expression(p);
    if (word(p, "elsif")) {
        Position next = position(p);
        ++p->at;
        expr->third = conditional_expression(p, next);
    } else {
        require_word(p, "else");
        expr->third = parse_expression(p);
        require_word(p, "end");
        require_word(p, "if");
    }
    leave(p);
    return expr;
}

static Expr *atom(Parser *p)
{
    Token token = p->unit->tokens.data[p->at];
    Expr *expr;
    if (take(p, '(')) {
        expr = parse_expression(p);
        require(p, ')');
    } else if (word(p, "function") || word(p, "procedure")) {
        expr = expr_node(p, EX_LAMBDA);
        expr->routine = parse_lambda(p);
    } else if (word(p, "if")) {
        Position pos = position(p);
        ++p->at;
        expr = conditional_expression(p, pos);
    } else if (word(p, "case")) {
        expr = expr_node(p, EX_CASE);
        ++p->at;
        expr->selection = parse_selection(p, true);
    } else if (peek(p) == '[') {
        expr = expr_node(p, EX_ARRAY);
        ++p->at;
        if (take(p, ':')) {
            expr->kind = EX_DICT;
            require(p, ']');
        } else if (!take(p, ']')) {
            do {
                Expr *value = parse_expression(p);
                PUSH(p->c, expr->arguments, ((Argument){.name = NONE, .value = value}));
                if (take(p, ':')) {
                    if (expr->arguments.count != 1 && expr->kind != EX_DICT)
                        fail(p->c, value->pos, "Cannot mix array elements and dictionary entries");
                    expr->kind = EX_DICT;
                    value = parse_expression(p);
                    PUSH(p->c, expr->arguments, ((Argument){.name = NONE, .value = value}));
                } else if (expr->kind == EX_DICT) {
                    fail(p->c, value->pos, "Expected a dictionary value after the key");
                }
            } while (take(p, ','));
            require(p, ']');
        }
    } else if (word(p, "true") || word(p, "false")) {
        expr = expr_node(p, EX_BOOL);
        expr->integer = take_word(p, "true");
        if (!expr->integer)
            ++p->at;
    } else if (token.kind == TOK_INT || token.kind == TOK_REAL || token.kind == TOK_TEXT || token.kind == TOK_NAME) {
        expr = expr_node(p, token.kind == TOK_INT ? EX_INT : token.kind == TOK_REAL ? EX_REAL :
                         token.kind == TOK_TEXT ? EX_TEXT : EX_NAME);
        expr->name = token.name;
        expr->integer = token.integer;
        ++p->at;
    } else {
        fail(p->c, position(p), "Expected an expression");
    }
    return expr;
}

static Expr *call(Parser *p, Expr *base)
{
    Expr *expr = expr_node(p, EX_CALL);
    expr->left = base;
    if (!take(p, ')')) {
        do {
            Argument arg = {.name = NONE};
            if (peek(p) == TOK_NAME && p->unit->tokens.data[p->at + 1].kind == TOK_ASSIGN) {
                arg.name = identifier(p);
                require(p, TOK_ASSIGN);
            }
            arg.borrow = take_word(p, "var");
            arg.value = parse_expression(p);
            PUSH(p->c, expr->arguments, arg);
        } while (take(p, ','));
        require(p, ')');
    }
    return expr;
}

static Expr *update(Parser *p, Expr *base)
{
    if (word(p, "end"))
        fail(p->c, position(p), "A record update needs a field assignment. Use the original value directly.");
    Expr *expr = expr_node(p, EX_WITH);
    expr->left = base;
    while (!take_word(p, "end")) {
        Position pos = position(p);
        Id name = identifier(p);
        for (Id i = 0; i < expr->arguments.count; ++i)
            if (expr->arguments.data[i].name == name)
                fail(p->c, pos, "Duplicate field %s", spelling(p->c, name));
        require(p, TOK_ASSIGN);
        Expr *value = parse_expression(p);
        require(p, ';');
        PUSH(p->c, expr->arguments, ((Argument){.name = name, .value = value}));
    }
    require_word(p, "with");
    return expr;
}

static Expr *primary(Parser *p)
{
    Expr *left = atom(p);
    for (;;) {
        if (take(p, '.')) {
            left = parse_member(p, left);
        } else if (take(p, '(')) {
            left = call(p, left);
        } else if (take(p, '[')) {
            Expr *expr = expr_node(p, EX_INDEX);
            expr->left = left;
            expr->right = parse_expression(p);
            if (take(p, TOK_RANGE))
                expr->third = parse_expression(p);
            require(p, ']');
            left = expr;
        } else {
            return take_word(p, "with") ? update(p, left) : left;
        }
    }
}

enum { PRECEDENCE_LOGICAL = 1, PRECEDENCE_NOT = 2, PRECEDENCE_COMPARISON = 3 };

static unsigned binary(const Parser *p, unsigned *op)
{
    *op = peek(p);
    switch (*op) {
    case '=': case TOK_NE: case '<': case TOK_LE: case '>': case TOK_GE: return PRECEDENCE_COMPARISON;
    case '+': case '-': return 4;
    case '*': case '/': return 5;
    }
    if (word(p, "and")) { *op = BIN_AND; return PRECEDENCE_LOGICAL; }
    if (word(p, "or")) { *op = BIN_OR; return PRECEDENCE_LOGICAL; }
    if (word(p, "xor")) { *op = BIN_XOR; return PRECEDENCE_LOGICAL; }
    if (word(p, "in")) { *op = BIN_IN; return PRECEDENCE_COMPARISON; }
    if (word(p, "is")) { *op = BIN_IS; return PRECEDENCE_COMPARISON; }
    if (word(p, "div")) { *op = BIN_DIV; return 5; }
    if (word(p, "mod")) { *op = BIN_MOD; return 5; }
    if (word(p, "shl")) { *op = BIN_SHL; return 5; }
    if (word(p, "shr")) { *op = BIN_SHR; return 5; }
    return 0;
}

static Expr *expression(Parser *p, unsigned minimum)
{
    enter(p);
    Expr *left;
    if (word(p, "cast")) {
        left = expr_node(p, EX_CAST);
        ++p->at;
        left->left = expression(p, 6);
        require_word(p, "as");
        left->name = parse_cast_target(p);
    } else if (word(p, "try")) {
        left = expr_node(p, EX_TRY);
        ++p->at;
        left->left = expression(p, 6);
    } else if (peek(p) == '-' || word(p, "not")) {
        if (minimum > PRECEDENCE_NOT && word(p, "not"))
            fail(p->c, position(p), "Reserved keyword cannot be used as an identifier: not");
        left = expr_node(p, EX_UNARY);
        left->op = word(p, "not") ? UN_NOT : '-';
        ++p->at;
        left->left = expression(p, left->op == UN_NOT ? PRECEDENCE_NOT : 6);
    } else {
        left = primary(p);
    }
    unsigned logical = 0;
    bool compared = false;
    for (;;) {
        unsigned op;
        unsigned precedence = binary(p, &op);
        if (precedence < minimum)
            break;
        if (precedence == PRECEDENCE_LOGICAL) {
            if (logical && logical != op)
                fail(p->c, position(p), "Use parentheses to mix and, or, and xor");
            logical = op;
        } else if (precedence == PRECEDENCE_COMPARISON) {
            if (compared)
                fail(p->c, position(p), "Use parentheses around chained comparisons");
            compared = true;
        }
        Expr *expr = expr_node(p, EX_BINARY);
        ++p->at;
        expr->op = op;
        expr->left = left;
        expr->right = op == BIN_IS ? parse_pattern(p) : expression(p, precedence + 1);
        left = expr;
    }
    leave(p);
    return left;
}

Expr *parse_expression(Parser *p)
{
    return expression(p, 1);
}

Expr *parse_additive(Parser *p)
{
    return expression(p, PRECEDENCE_COMPARISON + 1);
}
