/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"
#include "text/utf8.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    Compiler *c;
    Unit *unit;
    size_t offset;
} Lexer;

static unsigned next_byte(const Lexer *lexer, size_t delta)
{
    return lexer->offset < lexer->unit->length && delta < lexer->unit->length - lexer->offset
        ? lexer->unit->source[lexer->offset + delta] : 0;
}

static unsigned lower(unsigned ch)
{
    return ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch;
}

static bool letter(unsigned ch)
{
    ch = lower(ch);
    return (ch >= 'a' && ch <= 'z') || ch == '_';
}

static unsigned digit(unsigned ch)
{
    return ch >= '0' && ch <= '9' ? ch - '0' : 255;
}

static unsigned hex_digit(unsigned ch)
{
    ch = lower(ch);
    return ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : digit(ch);
}

static uint64_t number(Lexer *lexer, size_t start)
{
    if (digit(next_byte(lexer, 0)) >= 10)
        fail(lexer->c, (Position){lexer->unit, start}, "Expected digits");
    uint64_t value = 0;
    for (;;) {
        unsigned d = digit(next_byte(lexer, 0));
        if (d >= 10)
            return value;
        if (value > (UINT64_MAX - d) / 10)
            fail(lexer->c, (Position){lexer->unit, start}, "Integer literal is too large");
        value = value * 10 + d;
        ++lexer->offset;
        if (next_byte(lexer, 0) == '_') {
            ++lexer->offset;
            if (digit(next_byte(lexer, 0)) >= 10)
                fail(lexer->c, (Position){lexer->unit, start}, "Character code separators must be between digits");
        }
    }
}

static size_t skip_trivia(const uint8_t *source, size_t length, size_t at)
{
    while (at < length) {
        unsigned ch = source[at];
        if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
            ++at;
        } else if (ch == '/' && at + 1 < length && source[at + 1] == '/') {
            while (at < length && source[at] != '\n' && source[at] != '\r')
                ++at;
        } else {
            break;
        }
    }
    return at;
}

/* Read one string literal. Quoted pieces and character codes may span lines and may be
 * separated by whitespace or a line comment.
 */
static Id text(Lexer *lexer, Token *token)
{
    VECTOR(char) bytes = {0};
    const uint8_t *source = lexer->unit->source;
    size_t length = lexer->unit->length;
    size_t start = token->offset;
    token->single_quoted = source[start] == '\'';
    for (;;) {
        unsigned ch = next_byte(lexer, 0);
        ++lexer->offset;
        if (ch == '#') {
            uint64_t scalar = number(lexer, start);
            unsigned char encoded[4];
            size_t size = fpas_encode_scalar(scalar, encoded);
            if (!size)
                fail(lexer->c, (Position){lexer->unit, start}, "Invalid character code");
            for (size_t i = 0; i < size; ++i)
                PUSH(lexer->c, bytes, (char)encoded[i]);
        } else {
            for (;;) {
                ch = next_byte(lexer, 0);
                if (!ch)
                    fail(lexer->c, (Position){lexer->unit, start}, "Unterminated string");
                ++lexer->offset;
                if (ch == '\'') {
                    if (next_byte(lexer, 0) != '\'')
                        break;
                    ++lexer->offset;
                }
                PUSH(lexer->c, bytes, (char)ch);
            }
        }
        size_t next = skip_trivia(source, length, lexer->offset);
        if (next >= length || (source[next] != '\'' && source[next] != '#'))
            break;
        token->single_quoted = false;
        lexer->offset = next;
    }
    return intern(lexer->c, bytes.data, bytes.count);
}

static unsigned punctuation(Lexer *lexer, unsigned ch, size_t start)
{
    ++lexer->offset;
    unsigned next = next_byte(lexer, 0);
    if (ch == ':' && next == '=') {
        ++lexer->offset;
        return TOK_ASSIGN;
    }
    if (ch == '<' && (next == '=' || next == '>')) {
        ++lexer->offset;
        return next == '=' ? TOK_LE : TOK_NE;
    }
    if (ch == '>' && next == '=') {
        ++lexer->offset;
        return TOK_GE;
    }
    if (ch == '.' && next == '.') {
        ++lexer->offset;
        if (next_byte(lexer, 0) == '.') {
            ++lexer->offset;
            return TOK_ELLIPSIS;
        }
        return TOK_RANGE;
    }
    if (ch && strchr("@+-*/=<>:;.,()[]%", (int)ch))
        return ch;
    fail(lexer->c, (Position){lexer->unit, start}, "Unexpected character");
}

static void numeric_token(Lexer *lexer, Token *token)
{
    bool real = false;
    size_t start = lexer->offset;
    bool hex = next_byte(lexer, 0) == '$';
    if (hex)
        ++lexer->offset;
    unsigned base = hex ? 16 : 10;
    for (unsigned part = 0;; ++part) {
        if (hex_digit(next_byte(lexer, 0)) >= base)
            fail(lexer->c, (Position){lexer->unit, start}, "Expected numeric digits");
        do {
            ++lexer->offset;
            if (next_byte(lexer, 0) == '_') {
                ++lexer->offset;
                if (hex_digit(next_byte(lexer, 0)) >= base)
                    fail(lexer->c, (Position){lexer->unit, start}, "Numeric separators must be between digits");
            }
        } while (hex_digit(next_byte(lexer, 0)) < base);
        if (!hex && part == 0 && next_byte(lexer, 0) == '.' && digit(next_byte(lexer, 1)) < 10) {
            real = true;
            ++lexer->offset;
        } else if (!hex && part < 2 && lower(next_byte(lexer, 0)) == 'e') {
            part = 1;
            real = true;
            ++lexer->offset;
            if (next_byte(lexer, 0) == '+' || next_byte(lexer, 0) == '-')
                ++lexer->offset;
        } else {
            break;
        }
    }
    token->kind = real ? TOK_REAL : TOK_INT;
    const char *digits = (const char *)lexer->unit->source + start;
    size_t length = lexer->offset - start;
    if (memchr(digits, '_', length)) {
        char *clean = allocate(lexer->c, length, 1);
        size_t count = 0;
        for (size_t i = 0; i < length; ++i)
            if (digits[i] != '_')
                clean[count++] = digits[i];
        digits = clean;
        length = count;
    }
    token->name = intern(lexer->c, digits, length);
    if (!real) {
        uint64_t bits = 0;
        for (size_t i = hex ? 1 : 0; i < length; ++i) {
            unsigned d = hex_digit((unsigned char)digits[i]);
            if (bits > (UINT64_MAX - d) / base) {
                token->integer_overflow = true;
                bits = UINT64_MAX;
                break;
            }
            bits = bits * base + d;
        }
        token->integer = bits;
    }
}

static Token read_token(Lexer *lexer)
{
    unsigned ch = next_byte(lexer, 0);
    Token token = {.offset = lexer->offset, .name = NONE};
    if (letter(ch)) {
        do {
            ++lexer->offset;
            ch = next_byte(lexer, 0);
        } while (letter(ch) || digit(ch) < 10);
        token.kind = TOK_NAME;
        token.name = intern(lexer->c, (const char *)lexer->unit->source + token.offset,
                            lexer->offset - token.offset);
    } else if (digit(ch) < 10 || ch == '$') {
        numeric_token(lexer, &token);
    } else if (ch == '\'' || ch == '#') {
        token.kind = TOK_TEXT;
        token.name = text(lexer, &token);
    } else {
        token.kind = punctuation(lexer, ch, token.offset);
    }
    return token;
}

/* Only the active parser needs the tokens. Keep the buffer out of the compilation arena. */
static void append_token(Lexer *lexer, Token token)
{
    Unit *unit = lexer->unit;
    if (unit->tokens.count == unit->tokens.capacity) {
        size_t capacity = unit->tokens.capacity ? (size_t)unit->tokens.capacity * 2 : 128;
        if (capacity > UINT32_MAX || capacity > SIZE_MAX / sizeof(Token))
            fail(lexer->c, (Position){unit, token.offset}, "Too many tokens");
        Token *data = realloc(unit->tokens.data, capacity * sizeof(Token));
        if (!data)
            fail(lexer->c, (Position){unit, token.offset}, "Out of memory");
        unit->tokens.data = data;
        unit->tokens.capacity = (Id)capacity;
    }
    unit->tokens.data[unit->tokens.count++] = token;
}

static void emit_token(Lexer *lexer, unsigned kind, Id name)
{
    append_token(lexer, (Token){.kind = kind, .name = name, .offset = lexer->offset});
}

/* Emit #Format.Text(pattern, [expressions]) with original expression offsets. */
static void interpolation(Lexer *lexer)
{
    Compiler *c = lexer->c;
    Unit *unit = lexer->unit;
    unit->interpolates = true;
    emit_token(lexer, TOK_NAME, intern(c, "#Format", 7));
    emit_token(lexer, '.', NONE);
    emit_token(lexer, TOK_NAME, intern(c, "Text", 4));
    emit_token(lexer, '(', NONE);
    Id pattern = unit->tokens.count;
    emit_token(lexer, TOK_TEXT, NONE);
    emit_token(lexer, ',', NONE);
    emit_token(lexer, '[', NONE);
    VECTOR(char) bytes = {0};
    unsigned index = 0;
    lexer->offset += 2;
    for (;;) {
        unsigned ch = next_byte(lexer, 0);
        if (!ch || ch == '\r' || ch == '\n')
            fail(c, (Position){unit, lexer->offset}, "Unterminated interpolated string");
        ++lexer->offset;
        if ((ch == '"' || ch == '{' || ch == '}') && next_byte(lexer, 0) == ch) {
            ++lexer->offset;
            if (ch != '"')
                PUSH(c, bytes, (char)ch);
        } else if (ch == '"') {
            break;
        } else if (ch == '}') {
            fail(c, (Position){unit, lexer->offset - 1}, "Unexpected } in interpolated string");
        } else if (ch == '{') {
            if (index)
                emit_token(lexer, ',', NONE);
            char field[16];
            int length = snprintf(field, sizeof(field), "{%u", index++);
            for (int i = 0; i < length; ++i)
                PUSH(c, bytes, field[i]);
            Id first = unit->tokens.count;
            int depth = 0;
            for (;;) {
                ch = next_byte(lexer, 0);
                if (!ch || ch == '\r' || ch == '\n' || ch == '"')
                    fail(c, (Position){unit, lexer->offset}, "Expected } after the interpolated expression");
                if (ch == ' ' || ch == '\t') {
                    ++lexer->offset;
                    continue;
                }
                if (!depth && (ch == ',' || ch == ':' || ch == '}'))
                    break;
                Token item = read_token(lexer);
                if (item.kind == '(' || item.kind == '[')
                    ++depth;
                if ((item.kind == ')' || item.kind == ']') && depth > 0)
                    --depth;
                append_token(lexer, item);
            }
            if (first == unit->tokens.count)
                fail(c, (Position){unit, lexer->offset}, "Expected an interpolated expression");
            while ((ch = next_byte(lexer, 0)) != '}') {
                if (!ch || ch == '{' || ch == '"' || ch == '\n' || ch == '\r')
                    fail(c, (Position){unit, lexer->offset}, "Expected } after interpolated expression");
                PUSH(c, bytes, (char)ch);
                ++lexer->offset;
            }
            ++lexer->offset;
            ch = '}';
        }
        PUSH(c, bytes, (char)ch);
    }
    unit->tokens.data[pattern].name = intern(c, bytes.data, bytes.count);
    emit_token(lexer, ']', NONE);
    emit_token(lexer, ')', NONE);
}

void lex(Compiler *c, Unit *unit)
{
    if (!fpas_valid_utf8(unit->source, unit->length))
        fail(c, (Position){unit, 0}, "Invalid UTF-8 source");
    prepare_directives(c, unit);
    Lexer lexer = {c, unit, 0};
    if (unit->length >= 3 && unit->source[0] == 0xef && unit->source[1] == 0xbb && unit->source[2] == 0xbf)
        lexer.offset = 3;
    while (lexer.offset < unit->length) {
        lexer.offset = skip_trivia(unit->source, unit->length, lexer.offset);
        if (lexer.offset == unit->length)
            break;
        if (next_byte(&lexer, 0) == '$' && next_byte(&lexer, 1) == '"') {
            interpolation(&lexer);
        } else {
            append_token(&lexer, read_token(&lexer));
        }
    }
    append_token(&lexer, (Token){.offset = unit->length});
}
