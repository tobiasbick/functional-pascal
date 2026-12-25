/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

static Statement statement(Parser *p);

static Block *control_body(Parser *p, const char *until)
{
    Block *body = parse_block(p, until);
    if (!body->statements.count)
        fail(p->c, position(p), "A body needs a statement; write null; for none");
    return body;
}

static Statement conditional(Parser *p, Position pos)
{
    enter(p);
    Statement result = {.kind = ST_IF, .pos = pos};
    result.first = parse_expression(p);
    require_word(p, "then");
    result.body = control_body(p, "end");
    if (take_word(p, "elsif")) {
        result.other = allocate(p->c, 1, sizeof(*result.other));
        Statement next = conditional(p, position(p));
        PUSH(p->c, result.other->statements, next);
    } else {
        if (take_word(p, "else"))
            result.other = control_body(p, "end");
        require_word(p, "end");
        require_word(p, "if");
    }
    leave(p);
    return result;
}

static Block *parallel_bindings(Parser *p)
{
    enter(p);
    Block *block = allocate(p->c, 1, sizeof(*block));
    do {
        require_word(p, "const");
        Statement binding = {.kind = ST_CONST, .pos = position(p)};
        binding.name = unqualified_name(p, "binding");
        require(p, ':');
        binding.type = parse_type(p);
        require(p, TOK_ASSIGN);
        binding.first = parse_expression(p);
        require(p, ';');
        PUSH(p->c, block->statements, binding);
    } while (!take_word(p, "end"));
    require_word(p, "parallel");
    leave(p);
    return block;
}

static Statement statement(Parser *p)
{
    Statement result = {.pos = position(p), .type = NONE, .name = NONE};
    if (take_word(p, "begin")) {
        result.kind = ST_BLOCK;
        result.body = parse_block(p, "end");
        require_word(p, "end");
    } else if (take_word(p, "parallel")) {
        result.kind = ST_PARALLEL;
        if (take_word(p, "cpu")) {
            Token token = p->unit->tokens.data[p->at];
            Position pos = position(p);
            require(p, TOK_INT);
            if (token.integer_overflow || token.integer == 0 || token.integer > 100 ||
                spelling(p->c, token.name)[0] == '$')
                fail(p->c, pos, "CPU percentage must be a decimal integer from 1 to 100");
            result.cpu_percent = (uint32_t)token.integer;
            require(p, '%');
        }
        result.body = parallel_bindings(p);
    } else if (word(p, "var") || word(p, "const") || word(p, "using")) {
        if (take_word(p, "using")) {
            result.kind = ST_USING;
            require_word(p, "const");
        } else {
            result.kind = take_word(p, "var") ? ST_VAR : ST_CONST;
            if (result.kind == ST_CONST)
                require_word(p, "const");
        }
        result.name = unqualified_name(p, "binding");
        require(p, ':');
        result.type = parse_type(p);
        require(p, TOK_ASSIGN);
        result.first = parse_expression(p);
    } else if (take_word(p, "return")) {
        result.kind = ST_RETURN;
        if (peek(p) != ';')
            result.first = parse_expression(p);
    } else if (take_word(p, "if")) {
        result = conditional(p, result.pos);
    } else if (take_word(p, "while")) {
        result.kind = ST_WHILE;
        result.first = parse_expression(p);
        require_word(p, "do");
        result.body = control_body(p, "end");
        require_word(p, "end");
        require_word(p, "while");
    } else if (take_word(p, "repeat")) {
        result.kind = ST_REPEAT;
        result.body = control_body(p, "until");
        require_word(p, "until");
        result.first = parse_expression(p);
    } else if (take_word(p, "for")) {
        result.name = unqualified_name(p, "binding");
        require(p, ':');
        result.type = parse_type(p);
        if (take_word(p, "in")) {
            result.kind = ST_EACH;
            result.first = parse_expression(p);
            if (peek(p) == TOK_RANGE)
                fail(p->c, position(p), "Use := Low to High for a counted loop. Use in for iterables.");
        } else {
            result.kind = ST_FOR;
            require(p, TOK_ASSIGN);
            result.first = parse_expression(p);
            result.descending = take_word(p, "downto");
            if (!result.descending)
                require_word(p, "to");
            result.second = parse_expression(p);
        }
        require_word(p, "do");
        result.body = control_body(p, "end");
        require_word(p, "end");
        require_word(p, "for");
    } else if (take_word(p, "case")) {
        result.kind = ST_CASE;
        result.selection = parse_selection(p, false);
    } else if (take_word(p, "break")) {
        result.kind = ST_BREAK;
    } else if (take_word(p, "continue")) {
        result.kind = ST_CONTINUE;
    } else if (take_word(p, "null")) {
        result.kind = ST_NULL;
    } else if (take_word(p, "discard")) {
        result.kind = ST_DISCARD;
        result.first = parse_expression(p);
    } else {
        result.first = parse_expression(p);
        if (take(p, TOK_ASSIGN)) {
            result.kind = ST_ASSIGN;
            result.second = parse_expression(p);
        } else {
            result.kind = ST_CALL;
        }
    }
    require(p, ';');
    return result;
}

void check_statement_result(Compiler *c, const Statement *stmt, Id type)
{
    if (stmt->kind == ST_CALL && type != TY_VOID)
        fail(c, stmt->pos, "Function results must be used; write discard to ignore one");
    if (stmt->kind == ST_DISCARD && type == TY_VOID)
        fail(c, stmt->first->pos, "A procedure call has no value");
}

Block *parse_block(Parser *p, const char *until)
{
    enter(p);
    Block *block = allocate(p->c, 1, sizeof(*block));
    while (!word(p, until) && !word(p, "when") && !word(p, "else") && !word(p, "elsif")) {
        if (peek(p) == TOK_EOF)
            fail(p->c, position(p), "Unterminated statement block");
        Statement stmt = statement(p);
        PUSH(p->c, block->statements, stmt);
    }
    leave(p);
    return block;
}
