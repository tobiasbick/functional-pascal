/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"

#include <string.h>

static Id take_text(Parser *p, const char *message)
{
    if (peek(p) != TOK_TEXT)
        fail(p->c, position(p), "Expected %s", message);
    Position pos = position(p);
    Id text = p->unit->tokens.data[p->at].name;
    if (!p->c->strings.data[text].usable_name)
        fail(p->c, pos, "%s must be nonempty and contain no NUL", message);
    ++p->at;
    return text;
}

static bool base_character(unsigned char byte)
{
    return (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') ||
           (byte >= '0' && byte <= '9') || byte == '-' || byte == '_';
}

static Id joined_file(Compiler *c, Id base, const char *prefix, const char *suffix)
{
    const char *text = spelling(c, base);
    size_t name = strlen(text);
    size_t before = strlen(prefix);
    size_t after = strlen(suffix);
    if (name > SIZE_MAX - before || name + before > SIZE_MAX - after)
        fail(c, (Position){0}, "String too large");
    char *bytes = allocate(c, name + before + after, 1);
    memcpy(bytes, prefix, before);
    memcpy(bytes + before, text, name);
    memcpy(bytes + before + name, suffix, after);
    return intern(c, bytes, name + before + after);
}

static void add_file(Parser *p, CLibrary *library, uint32_t os, Id file)
{
    PUSH(p->c, library->files, ((CFile){.os = os, .file = file}));
}

static void convention_files(Parser *p, CLibrary *library)
{
    Position pos = position(p);
    Id base = take_text(p, "a C library name");
    FpasString text = p->c->strings.data[base];
    for (size_t i = 0; i < text.length; ++i)
        if (!base_character((unsigned char)text.bytes[i]))
            fail(p->c, pos, "A C library base name accepts ASCII letters, digits, _ and -");
    add_file(p, library, FPAS_OS_WINDOWS, joined_file(p->c, base, "", ".dll"));
    add_file(p, library, FPAS_OS_LINUX, joined_file(p->c, base, "lib", ".so"));
    add_file(p, library, FPAS_OS_MACOS, joined_file(p->c, base, "lib", ".dylib"));
}

static uint32_t library_os(Parser *p)
{
    Position pos = position(p);
    if (take_word(p, "windows"))
        return FPAS_OS_WINDOWS;
    if (take_word(p, "linux"))
        return FPAS_OS_LINUX;
    if (take_word(p, "macos"))
        return FPAS_OS_MACOS;
    fail(p->c, pos, "Expected windows, linux or macos");
}

static void listed_files(Parser *p, CLibrary *library)
{
    unsigned seen = 0;
    while (!word(p, "end")) {
        Position pos = position(p);
        uint32_t os = library_os(p);
        if ((seen & (1u << os)) != 0)
            fail(p->c, pos, "The C library already lists this operating system");
        seen |= 1u << os;
        do
            add_file(p, library, os, take_text(p, "a C library file"));
        while (take(p, ','));
        require(p, ';');
    }
    if (library->files.count == 0)
        fail(p->c, position(p), "A C library lists at least one file");
    require_word(p, "end");
    require_word(p, "library");
}

void skip_library(Parser *p)
{
    if (!take_word(p, "library"))
        return;
    if (peek(p) == TOK_NAME)
        ++p->at;
    if (peek(p) == TOK_TEXT) {
        ++p->at;
    } else {
        while (peek(p) != TOK_EOF && !word(p, "end"))
            ++p->at;
        take_word(p, "end");
        take_word(p, "library");
    }
    take(p, ';');
}

void parse_library(Parser *p, bool visible)
{
    Position start = position(p);
    if (visible)
        fail(p->c, start, "A C library is private to its unit; export its routines instead");
    require_word(p, "library");
    Position pos = position(p);
    PUSH(p->c, p->values, p->at);
    Id name = unqualified_name(p, "declaration");
    CLibrary library = {.unit = p->unit, .pos = pos, .name = name};
    if (peek(p) == TOK_TEXT)
        convention_files(p, &library);
    else
        listed_files(p, &library);
    require(p, ';');
    PUSH(p->c, p->c->libraries, library);
}

static bool c_scalar(Compiler *c, Id type)
{
    if ((type >= FPAS_TYPE_INT8 && type <= FPAS_TYPE_INT64) ||
        (type >= FPAS_TYPE_UINT8 && type <= FPAS_TYPE_UINT64) ||
        type == FPAS_TYPE_FLOAT32 || type == FPAS_TYPE_FLOAT64)
        return true;
    const Type *layout = type_at(c, type);
    if (!layout)
        return false;
    if (layout->kind == TY_CPOINTER)
        return true;
    if (layout->kind != TY_OPTION)
        return false;
    const Type *inner = type_at(c, layout->first);
    return inner && inner->kind == TY_CPOINTER;
}

static bool c_signature_type(Compiler *c, Id type, bool borrow)
{
    if (type == TY_BOOL || c_scalar(c, type) || (!borrow && type == TY_STRING))
        return true;
    const Type *layout = type_at(c, type);
    if (layout && layout->kind == TY_OPTION) {
        if (!borrow && layout->first == TY_STRING)
            return true;
        layout = type_at(c, layout->first);
    }
    /* Check T and option of T again when the signature has concrete arguments. */
    return layout && layout->kind == TY_PARAMETER;
}

void check_c_pointer_target(Compiler *c, Id target, Position pos)
{
    const Type *type = type_at(c, target);
    if (type && type->kind == TY_OPAQUE)
        return;
    if (!type || type->kind != TY_CALL)
        fail(c, pos, "The bootstrap compiler supports cpointer only for opaque C types and callable signatures");
    if (type->first != TY_VOID && !c_signature_type(c, type->first, false))
        fail(c, pos, "cpointer needs a C-compatible or opaque target type");
    for (Id i = 0; i < type->fields.count; ++i) {
        const Field *field = &type->fields.data[i];
        if (!c_signature_type(c, field->type, field->borrow))
            fail(c, pos, "cpointer needs a C-compatible or opaque target type");
    }
}

Id find_library(const Compiler *c, const Unit *unit, Id name)
{
    for (Id i = 0; i < c->libraries.count; ++i)
        if (c->libraries.data[i].unit == unit && c->libraries.data[i].name == name)
            return i;
    return NONE;
}

void parse_external_symbol(Parser *p, Id *library, Id *symbol)
{
    require_word(p, "external");
    Position pos = position(p);
    Id library_name = identifier(p);
    *library = find_library(p->c, p->unit, library_name);
    if (*library == NONE)
        fail(p->c, pos, "Unknown C library %s", spelling(p->c, library_name));
    require_word(p, "name");
    *symbol = take_text(p, "a C symbol");
    require(p, ';');
}

void parse_external(Parser *p, Function *fn)
{
    if (fn->owner || fn->parent)
        fail(p->c, fn->pos, "Only top-level routines can be external");
    if (fn->generic.items.count)
        fail(p->c, fn->pos, "Generic routines cannot be external");
    parse_external_symbol(p, &fn->c_library, &fn->c_symbol);
    fn->external = true;
}

static void check_external(Compiler *c, const Function *fn)
{
    Id result = resolve_type(c, fn->result, NULL, fn->pos);
    bool raw = fn->runtime_flags != 0;
    if (result != TY_VOID && !c_scalar(c, result) && !(raw && (result == TY_ADDRESS || result == TY_BOOL)))
        fail(c, fn->pos, "Unsupported C result type");
    for (Id i = 0; i < fn->parameters.count; ++i) {
        Field field = fn->parameters.data[i];
        Id type = resolve_type(c, field.type, NULL, fn->pos);
        if (field.borrow || (type != TY_STRING && !c_scalar(c, type) && !(raw && (type == TY_ADDRESS || type == TY_BOOL))))
            fail(c, fn->pos, "Unsupported C parameter type or mode");
    }
}

void check_foreign_types(Parser *p)
{
    for (Id i = 0; i < p->c_types.count; ++i) {
        CTypeUse use = p->c_types.data[i];
        Id resolved = resolve_type(p->c, use.type, NULL, use.pos);
        const Type *target = type_at(p->c, resolved);
        if (use.data && target && target->kind == TY_CALL)
            fail(p->c, use.pos, "An external constant needs a C data pointer type");
    }
    for (Id i = p->unit->routines.first; i < p->unit->routines.end; ++i) {
        const Function *fn = p->c->routines.data[i];
        if (fn->external)
            check_external(p->c, fn);
    }
}
