/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"
#include "platform/filesystem/files.h"

#include <stdlib.h>
#include <string.h>

enum { MAX_SOURCE_BYTES = 16 * 1024 * 1024 };

const Import *find_import(const Unit *unit, Id name)
{
    for (Id i = 0; i < unit->imports.count; ++i)
        if (unit->imports.data[i].name == name)
            return &unit->imports.data[i];
    return NULL;
}

static Unit *load(Compiler *c, const char *path, Id expected, unsigned depth, Position origin);

static Id qualified_name(Parser *p)
{
    Id part = declaration_name(p);
    if (peek(p) != '.')
        return part;
    VECTOR(char) name = {0};
    for (;;) {
        FpasString text = p->c->strings.data[part];
        for (size_t i = 0; i < text.length; ++i)
            PUSH(p->c, name, text.bytes[i]);
        if (!take(p, '.'))
            break;
        PUSH(p->c, name, '.');
        part = declaration_name(p);
    }
    return intern(p->c, name.data, name.count);
}

static void imports(Parser *p, unsigned depth)
{
    Compiler *c = p->c;
    bool implicit = p->unit->interpolates;
    while (true) {
        Import import = {0};
        Position pos = position(p);
        if (take_word(p, "uses")) {
            Position unit_pos = position(p);
            import.unit_name = qualified_name(p);
            for (Id i = 0; i < p->unit->imports.count; ++i)
                if (p->unit->imports.data[i].unit_name == import.unit_name)
                    fail(c, unit_pos, "Duplicate import %s", spelling(c, import.unit_name));
            require_word(p, "as");
            pos = position(p);
            import.name = unqualified_name(p, "unit alias");
            require(p, ';');
        } else if (implicit) {
            implicit = false;
            import.name = intern(c, "#Format", 7);
            import.unit_name = intern(c, "Std.Text.Format", 15);
        } else {
            break;
        }
        Id name = import.unit_name;
        const char *ns = spelling(c, name);
        if (strcmp(ns, "Std.Io.Fs") == 0 || strcmp(ns, "Std.Io.Fs.Native") == 0) {
            import.kind = UNIT_FS;
        } else if (strcmp(ns, "Std.Process") == 0) {
            import.kind = UNIT_PROCESS;
        } else if (strcmp(ns, "Std.Collections.Native") == 0) {
            import.kind = UNIT_COLLECTIONS;
        } else if (strcmp(ns, "Std.Test.Native") == 0) {
            import.kind = UNIT_TEST_NATIVE;
        } else if (strcmp(ns, "Std.Reflection.Native") == 0) {
            import.kind = UNIT_REFLECTION_NATIVE;
        } else if (strcmp(ns, "Std.Reflection") == 0 && !c->standard_root) {
            import.kind = UNIT_REFLECTION;
        } else if (strcmp(ns, "Runtime") == 0) {
            import.kind = UNIT_RUNTIME;
        } else if (strcmp(ns, "Runtime.Memory") == 0) {
            import.kind = UNIT_MEMORY;
        } else if (strcmp(ns, "Runtime.Layout") == 0) {
            import.kind = UNIT_LAYOUT;
        } else if (strcmp(ns, "Compiler.Native") == 0) {
            import.kind = UNIT_CODEGEN;
        } else {
            bool standard = strncmp(ns, "Std.", 4) == 0;
            if (strcmp(ns, "Std") == 0 || (standard && c->standard_root == NULL))
                fail(c, pos, "Unknown unit %s", ns);
            const char *directory = standard ? c->standard_root : c->directory;
            const char *suffix = standard ? ns + 4 : ns;
            size_t base = strlen(directory), count = strlen(suffix);
            size_t separator = standard ? 1 : 0;
            if (count > SIZE_MAX - sizeof(".fpas") - separator ||
                base > SIZE_MAX - sizeof(".fpas") - separator - count)
                fail(c, pos, "Unit path is too long");
            char *file = allocate(c, base + separator + count + sizeof(".fpas"), 1);
            memcpy(file, directory, base);
            if (standard)
                file[base++] = '/';
            for (size_t i = 0; i < count; ++i) {
                char ch = suffix[i];
                if (ch >= 'A' && ch <= 'Z')
                    ch = (char)(ch + ('a' - 'A'));
                file[base + i] = ch == '.' ? '/' : ch;
            }
            memcpy(file + base + count, ".fpas", sizeof(".fpas"));
            import.unit = load(c, file, name, depth + 1, pos);
        }
        PUSH(c, p->unit->imports, import);
        if (implicit && strcmp(ns, "Std.Text.Format") == 0) {
            implicit = false;
            import.name = intern(c, "#Format", 7);
            PUSH(c, p->unit->imports, import);
        }
    }
}

static Unit *load(Compiler *c, const char *path, Id expected, unsigned depth, Position origin)
{
    if (depth > 64)
        fail(c, origin, "Unit import nesting is too deep");
    for (Id i = 0; i < c->units.count; ++i) {
        Unit *unit = c->units.data[i];
        if (strcmp(unit->path, path) == 0) {
            if (unit->loading)
                fail(c, origin, "Circular unit import of %s", path);
            if (unit->import_name != expected)
                fail(c, (Position){unit, 0}, "Expected unit %s", spelling(c, expected));
            return unit;
        }
    }

    Unit *unit = allocate(c, 1, sizeof(*unit));
    unit->path = path;
    unit->import_name = expected;
    unit->loading = true;
    PUSH(c, c->units, unit);
    FpasHostBytes file = {(const uint8_t *)path, strlen(path)};
    FpasHostReply reply = fpas_file_read(file, MAX_SOURCE_BYTES, &unit->source, NULL);
    if (reply.status == FPAS_HOST_IO_ERROR && reply.error == FPAS_IO_LIMIT)
        fail(c, origin, "File exceeds bootstrap source size or memory limit: %s", path);
    if (reply.status != FPAS_HOST_OK) {
        if (expected != NONE && file.length <= SIZE_MAX - 2) {
            char *kernel = allocate(c, file.length + 2, 1);
            memcpy(kernel, path, file.length);
            memcpy(kernel + file.length, "m", 2);
            FpasHostBytes candidate = {(const uint8_t *)kernel, file.length + 1};
            uint8_t *probe = NULL;
            FpasHostReply found = fpas_file_read(candidate, 1, &probe, NULL);
            free(probe);
            if (found.status == FPAS_HOST_OK ||
                (found.status == FPAS_HOST_IO_ERROR && found.error == FPAS_IO_LIMIT))
                fail(c, origin, "Unit %s requires the self-hosted compiler (%s)",
                     spelling(c, expected), kernel);
        }
        fail(c, origin, "Cannot read FPAS source %s", path);
    }
    unit->length = reply.value.bytes.length;
    lex(c, unit);

    Parser p = {.c = c, .unit = unit};
    bool program = expected == NONE;
    require_word(&p, program ? "program" : "unit");
    Id name = qualified_name(&p);
    if (!program && name != expected)
        fail(c, position(&p), "Expected unit %s", spelling(c, expected));
    require(&p, ';');
    imports(&p, depth);
    parse_declarations(&p, program);
    if (program) {
        Function *fn = allocate(c, 1, sizeof(*fn));
        fn->unit = unit;
        fn->name = name;
        fn->pos = position(&p);
        require_word(&p, "begin");
        fn->body = parse_block(&p, "end");
        require_word(&p, "end");
        require(&p, ';');
        require_word(&p, "end");
        require_word(&p, "program");
        require(&p, ';');
        c->entry = function_add(c, fn);
    } else {
        require_word(&p, "end");
        require_word(&p, "unit");
        require(&p, ';');
    }
    require(&p, TOK_EOF);
    check_unit_names(&p);
    check_foreign_types(&p);
    free(unit->tokens.data);
    unit->tokens.data = NULL;
    unit->tokens.count = unit->tokens.capacity = 0;
    unit->loading = false;
    return unit;
}

void parse_program(Compiler *c, const char *path)
{
    size_t base = 0;
    for (size_t i = 0; path[i]; ++i)
        if (path[i] == '/'
#ifdef _WIN32
            || path[i] == '\\'
#endif
        )
            base = i + 1;
    char *directory = allocate(c, base + 1, 1);
    memcpy(directory, path, base);
    c->directory = directory;
    (void)load(c, path, NONE, 0, (Position){0});
}
