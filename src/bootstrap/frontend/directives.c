/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"
#include "diagnostic_codes.h"
#include "codegen/target.h"

#include <stdnoreturn.h>
#include <string.h>

typedef struct {
    size_t opening;
    bool parent_active;
    bool active;
    bool taken;
    bool saw_else;
} Branch;

typedef struct {
    Compiler *c;
    Unit *unit;
    VECTOR(Branch) frames;
    size_t error_at;
    char *error_text;
} DirectiveState;

typedef struct {
    DirectiveState *selection;
    size_t at;
    size_t past;
} Cursor;

static bool name_start(unsigned ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

static bool name_char(unsigned ch)
{
    return name_start(ch) || (ch >= '0' && ch <= '9');
}

static unsigned byte_at(const Cursor *in)
{
    return in->at < in->past ? in->selection->unit->source[in->at] : 0;
}

static _Noreturn void fail_at(const Cursor *in, size_t at, const char *message)
{
    fail(in->selection->c, (Position){in->selection->unit, at}, FPAS_DIAG_DIRECTIVE ": %s", message);
}

static char *concat(Compiler *c, const char *prefix, const char *name, const char *suffix)
{
    size_t prefix_len = strlen(prefix);
    size_t name_len = strlen(name);
    size_t suffix_len = strlen(suffix);
    char *text = allocate(c, prefix_len + name_len + suffix_len + 1, 1);
    memcpy(text, prefix, prefix_len);
    memcpy(text + prefix_len, name, name_len);
    memcpy(text + prefix_len + name_len, suffix, suffix_len + 1);
    return text;
}

static void skip_spaces(Cursor *in)
{
    while (byte_at(in) == ' ' || byte_at(in) == '\t')
        ++in->at;
}

static char *read_name(Cursor *in)
{
    skip_spaces(in);
    if (!name_start(byte_at(in)))
        return "";
    size_t start = in->at;
    while (name_char(byte_at(in))) {
        if (byte_at(in) >= 'A' && byte_at(in) <= 'Z')
            fail_at(in, in->at, "Use lowercase names, properties and operators in compiler directives.");
        ++in->at;
    }
    size_t count = in->at - start;
    char *name = allocate(in->selection->c, count + 1, 1);
    const uint8_t *source = in->selection->unit->source;
    memcpy(name, source + start, count);
    return name;
}

static bool match_word(Cursor *in, const char *word)
{
    size_t start = in->at;
    if (strcmp(read_name(in), word) == 0)
        return true;
    in->at = start;
    return false;
}

static bool take_symbol(Cursor *in, unsigned ch)
{
    skip_spaces(in);
    if (byte_at(in) != ch)
        return false;
    ++in->at;
    return true;
}

static void expect_end(Cursor *in)
{
    skip_spaces(in);
    if (in->at < in->past && !(byte_at(in) == '/' && in->at + 1 < in->past &&
                               in->selection->unit->source[in->at + 1] == '/'))
        fail_at(in, in->at, "Unexpected text after compiler directive");
}

static char *read_string(Cursor *in)
{
    skip_spaces(in);
    size_t start = in->at;
    if (!take_symbol(in, '\''))
        fail_at(in, start, "Expected a single-quoted string in compiler directive");
    const uint8_t *source = in->selection->unit->source;
    VECTOR(char) bytes = {0};
    while (in->at < in->past) {
        unsigned ch = source[in->at++];
        if (ch == '\'') {
            if (byte_at(in) != '\'') {
                if (!bytes.count)
                    return "";
                PUSH(in->selection->c, bytes, '\0');
                return bytes.data;
            }
            ++in->at;
        }
        PUSH(in->selection->c, bytes, (char)ch);
    }
    fail_at(in, start, "Unterminated string in compiler directive");
}

static bool read_or(Cursor *in, unsigned depth);

static bool read_comparison(Cursor *in)
{
    skip_spaces(in);
    size_t start = in->at;
    if (strcmp(read_name(in), "target") != 0 || !take_symbol(in, '.'))
        fail_at(in, start, "Expected target.os or target.arch");
    char *field = read_name(in);
    if (strcmp(field, "os") != 0 && strcmp(field, "arch") != 0)
        fail_at(in, start, "Expected target.os or target.arch");
    const char *value = strcmp(field, "os") == 0 ? FPN_TARGET_OS_NAME : FPN_TARGET_ARCH_NAME;
    bool equal = true;
    if (!take_symbol(in, '=')) {
        if (!take_symbol(in, '<') || byte_at(in) != '>')
            fail_at(in, in->at, "Expected = or <> in compiler directive");
        ++in->at;
        equal = false;
    }
    char *text = read_string(in);
    return (strcmp(value, text) == 0) == equal;
}

static bool read_term(Cursor *in, unsigned depth)
{
    if (depth > 128)
        fail_at(in, in->at, "Source nesting is too deep");
    if (match_word(in, "not"))
        return !read_term(in, depth + 1);
    if (take_symbol(in, '(')) {
        bool value = read_or(in, depth + 1);
        if (!take_symbol(in, ')'))
            fail_at(in, in->at, "Expected ) in compiler directive");
        return value;
    }
    return read_comparison(in);
}

static bool read_and(Cursor *in, unsigned depth)
{
    bool value = read_term(in, depth);
    while (match_word(in, "and")) {
        bool following = read_term(in, depth);
        value = value && following;
    }
    return value;
}

static bool read_or(Cursor *in, unsigned depth)
{
    bool value = read_and(in, depth);
    while (match_word(in, "or")) {
        bool following = read_and(in, depth);
        value = value || following;
    }
    return value;
}

static bool read_condition(Cursor *in)
{
    bool value = read_or(in, 0);
    expect_end(in);
    return value;
}

static bool active(const DirectiveState *sel)
{
    return !sel->frames.count || sel->frames.data[sel->frames.count - 1].active;
}

static void open_branch(DirectiveState *sel, size_t at, bool chosen)
{
    bool parent = active(sel);
    Branch frame = {at, parent, parent && chosen, chosen, false};
    PUSH(sel->c, sel->frames, frame);
}

static void next_branch(DirectiveState *sel, Cursor *in, size_t at, const char *name)
{
    if (!sel->frames.count)
        fail_at(in, at, concat(sel->c, "#", name, " has no matching #if"));
    uint32_t index = sel->frames.count - 1;
    if (sel->frames.data[index].saw_else)
        fail_at(in, at, concat(sel->c, "#", name, " cannot follow #else"));
    bool chosen = true;
    if (strcmp(name, "else") == 0) {
        expect_end(in);
        sel->frames.data[index].saw_else = true;
    } else {
        chosen = read_condition(in);
    }
    Branch *frame = &sel->frames.data[index];
    frame->active = frame->parent_active && !frame->taken && chosen;
    frame->taken = frame->taken || chosen;
}

static void select_line(DirectiveState *sel, Cursor *in, size_t at)
{
    char *name = read_name(in);
    if (strcmp(name, "if") == 0) {
        open_branch(sel, at, read_condition(in));
    } else if (strcmp(name, "elsif") == 0 || strcmp(name, "else") == 0) {
        next_branch(sel, in, at, name);
    } else if (strcmp(name, "endif") == 0) {
        expect_end(in);
        if (!sel->frames.count)
            fail_at(in, at, "#endif has no matching #if");
        --sel->frames.count;
    } else if (strcmp(name, "error") == 0) {
        char *message = read_string(in);
        expect_end(in);
        if (active(sel) && !sel->error_text) {
            sel->error_at = at;
            sel->error_text = message;
        }
    } else {
        fail_at(in, at, concat(sel->c, "Unknown compiler directive #", name, ""));
    }
}

static bool quoted_after(const uint8_t *text, size_t first, size_t past, bool open)
{
    bool quoted = open;
    bool template_text = false;
    bool field = false, literal = false;
    for (size_t at = first; at < past; ++at) {
        if (template_text) {
            uint8_t ch = text[at];
            if (field && ch == 39)
                literal = !literal;
            else if (!literal && (ch == 34 || ch == 123)) {
                if (at + 1 < past && text[at + 1] == ch)
                    ++at;
                else if (ch == 34)
                    template_text = false;
                else
                    field = true;
            } else if (!literal && ch == 125) {
                field = false;
            }
        } else if (!quoted && at > first && text[at - 1] == 36 && text[at] == 34) {
            template_text = true;
        } else if (text[at] == '\'') {
            quoted = !quoted;
        } else if (!quoted && text[at] == '/' && at + 1 < past && text[at + 1] == '/') {
            return false;
        }
    }
    return quoted;
}

static size_t line_past(const uint8_t *text, size_t length, size_t first)
{
    size_t at = first;
    while (at < length && text[at] != '\n' && text[at] != '\r')
        ++at;
    return at;
}

static size_t after_line(const uint8_t *text, size_t length, size_t past)
{
    if (past == length)
        return past;
    if (text[past] == '\r' && past + 1 < length && text[past + 1] == '\n')
        return past + 2;
    return past + 1;
}

static void blank(Unit *unit, size_t first, size_t past)
{
    for (size_t at = first; at < past; ++at)
        if (unit->source[at] != '\n' && unit->source[at] != '\r')
            unit->source[at] = ' ';
}

static bool may_contain_directives(const uint8_t *text, size_t length)
{
    for (size_t at = 0; at + 1 < length; ++at)
        if (text[at] == '#' && name_start(text[at + 1]))
            return true;
    return false;
}

void prepare_directives(Compiler *c, Unit *unit)
{
    uint8_t *text = unit->source;
    size_t length = unit->length;
    if (!may_contain_directives(text, length))
        return;
    DirectiveState sel = {.c = c, .unit = unit};
    bool quoted = false;
    size_t line = length >= 3 && text[0] == 0xef && text[1] == 0xbb && text[2] == 0xbf ? 3 : 0;
    while (line < length) {
        size_t past = line_past(text, length, line);
        size_t next = after_line(text, length, past);
        size_t at = line;
        while (at < past && (text[at] == ' ' || text[at] == '\t'))
            ++at;
        if (!quoted && at + 1 < past && text[at] == '#' && name_start(text[at + 1])) {
            Cursor input = {&sel, at + 1, past};
            select_line(&sel, &input, at);
            blank(unit, line, next);
        } else if (active(&sel)) {
            quoted = quoted_after(text, at, past, quoted);
        } else {
            blank(unit, line, next);
        }
        line = next;
    }
    if (sel.frames.count) {
        size_t at = sel.frames.data[sel.frames.count - 1].opening;
        fail(c, (Position){unit, at}, FPAS_DIAG_DIRECTIVE ": Missing #endif for compiler directive");
    }
    if (sel.error_text)
        fail(c, (Position){unit, sel.error_at}, FPAS_DIAG_ACTIVE_ERROR ": %s", sel.error_text);
}
