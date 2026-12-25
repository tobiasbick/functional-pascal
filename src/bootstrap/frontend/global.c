/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

static bool external_global(Parser scan)
{
    unsigned nesting = 0;
    while (peek(&scan) != TOK_EOF) {
        unsigned token = peek(&scan);
        if (nesting == 0) {
            if (word(&scan, "external"))
                return true;
            if (token == ';' || token == TOK_ASSIGN)
                return false;
        }
        if (token == '(' || token == '[')
            ++nesting;
        else if (token == ')' || token == ']') {
            if (nesting == 0)
                return false;
            --nesting;
        }
        ++scan.at;
    }
    return false;
}

void parse_global(Parser *p, bool visible)
{
    Position pos = position(p);
    bool mutable = take_word(p, "var");
    if (!mutable)
        require_word(p, "const");
    Global *g = allocate(p->c, 1, sizeof(*g));
    g->name_offset = position(p).offset;
    g->name = unqualified_name(p, "declaration");
    g->unit = p->unit;
    g->mutable = mutable;
    g->visible = visible;
    require(p, ':');
    if (external_global(*p)) {
        if (mutable)
            fail(p->c, pos, "An external data binding must be a const");
        parse_external_data_type(p);
        Id library, symbol;
        parse_external_symbol(p, &library, &symbol);
        g->type = TY_ADDRESS;
        g->external = true;
    } else {
        g->type = parse_type(p);
        require(p, TOK_ASSIGN);
        g->expression = parse_expression(p);
        require(p, ';');
    }
    PUSH(p->c, p->c->globals, g);
}
