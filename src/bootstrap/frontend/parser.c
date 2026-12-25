/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

#include <string.h>

Position position(const Parser *p)
{
    return (Position){p->unit, p->unit->tokens.data[p->at].offset};
}

unsigned peek(const Parser *p)
{
    return p->unit->tokens.data[p->at].kind;
}

bool word(const Parser *p, const char *name)
{
    return peek(p) == TOK_NAME && strcmp(spelling(p->c, p->unit->tokens.data[p->at].name), name) == 0;
}

bool take_word(Parser *p, const char *name)
{
    if (!word(p, name))
        return false;
    ++p->at;
    return true;
}

bool take(Parser *p, unsigned kind)
{
    if (peek(p) != kind)
        return false;
    if (kind != TOK_EOF)
        ++p->at;
    return true;
}

void require_word(Parser *p, const char *name)
{
    if (!take_word(p, name))
        fail(p->c, position(p), "Expected %s", name);
}

void require(Parser *p, unsigned kind)
{
    if (!take(p, kind)) {
        if (kind == ';' && word(p, "of"))
            fail(p->c, position(p), "Explicit generic arguments are only allowed in type positions");
        const char *expected;
        switch (kind) {
        case TOK_EOF: expected = "end of source"; break;
        case TOK_NAME: expected = "a name"; break;
        case TOK_INT: expected = "an integer literal"; break;
        case TOK_REAL: expected = "a real literal"; break;
        case TOK_TEXT: expected = "a string literal"; break;
        case TOK_ASSIGN: expected = ":="; break;
        case TOK_NE: expected = "<>"; break;
        case TOK_LE: expected = "<="; break;
        case TOK_GE: expected = ">="; break;
        case TOK_RANGE: expected = ".."; break;
        default: fail(p->c, position(p), "Expected '%c'", (int)kind);
        }
        fail(p->c, position(p), "Expected %s", expected);
    }
}

Id identifier(Parser *p)
{
    if (peek(p) != TOK_NAME)
        fail(p->c, position(p), "Expected a name");
    if (word(p, "cast"))
        fail(p->c, position(p), "Reserved keyword cannot be used as an identifier: cast");
    if (word(p, "union"))
        fail(p->c, position(p), "Reserved keyword cannot be used as an identifier: union");
    return p->unit->tokens.data[p->at++].name;
}

Id declaration_name(Parser *p)
{
    /* Match the reserved words in Compiler.Syntax.Tokens. Pattern constructors
       and the parameter Self are handled by their own syntax. */
    static const char *const keywords[] = {
        "program", "unit", "uses", "const", "var", "function", "procedure", "begin",
        "end", "return", "if", "then", "else", "case", "of", "for", "to", "downto",
        "in", "do", "while", "repeat", "until", "and", "or", "not", "xor", "div",
        "mod", "shl", "shr", "true", "false", "type", "record", "union", "enum",
        "array", "panic", "break", "continue", "result", "option", "Ok", "Error",
        "error", "Some", "None", "try", "cast", "public", "discard", "parallel",
        "dict", "with", "static", "Equatable", "Comparable", "Numeric", "Printable",
        "Self", "elsif", "when", "null", "is", "distinct", "opaque", "cpointer",
        "where", "requires", "ensures", "using", "library", "external", "constraint"
    };
    Position pos = position(p);
    Id id = identifier(p);
    const char *name = spelling(p->c, id);
    if (strcmp(name, "_") == 0)
        fail(p->c, pos, "The pattern wildcard _ cannot be used as an identifier");
    for (size_t i = 0; i < sizeof keywords / sizeof keywords[0]; ++i)
        if (strcmp(name, keywords[i]) == 0)
            fail(p->c, pos, "Reserved keyword cannot be used as an identifier: %s", name);
    return id;
}

void enter(Parser *p)
{
    if (++p->depth > 128)
        fail(p->c, position(p), "Source nesting is too deep");
}

void leave(Parser *p)
{
    --p->depth;
}
