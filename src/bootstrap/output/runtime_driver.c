/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "compiler.h"
#include "codegen/target.h"
#include "output/runtime_source.h"
#include "platform/entry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Loader-map lines separate the symbol and library with one ASCII space. */
static bool map_text(FpasString value, bool symbol)
{
    return value.length != 0 && memchr(value.bytes, 0, value.length) == NULL &&
           memchr(value.bytes, '\r', value.length) == NULL && memchr(value.bytes, '\n', value.length) == NULL &&
           (!symbol || memchr(value.bytes, ' ', value.length) == NULL);
}

static bool write_import_names(const FpasProgram *program, const char *path)
{
    FILE *out = fpas_bootstrap_open(path, "wb");
    if (!out) {
        perror(path);
        return false;
    }
    for (size_t i = 0; i < program->c_import_count; ++i) {
        const FpasCImport *import = &program->c_imports[i];
        const FpasCLibrary *library = &program->c_libraries[import->library];
        for (size_t candidate = 0; candidate < library->file_count; ++candidate) {
            const FpasCFile *file = &library->files[candidate];
            if (file->os != FPN_TARGET_OS_ID)
                continue;
            FpasString symbol = program->strings[import->symbol], name = program->strings[file->file];
            if (!map_text(symbol, true) || !map_text(name, false)) {
                fputs("Runtime import names cannot contain line delimiters\n", stderr);
                (void)fclose(out);
                (void)fpas_bootstrap_remove(path);
                return false;
            }
            if (fwrite(symbol.bytes, 1, symbol.length, out) != symbol.length ||
                fputc(' ', out) == EOF || fwrite(name.bytes, 1, name.length, out) != name.length ||
                fputc('\n', out) == EOF) {
                (void)fclose(out);
                goto write_error;
            }
            break;
        }
    }
    if (fclose(out) == 0)
        return true;
write_error:
    fprintf(stderr, "Cannot write runtime imports: %s\n", path);
    (void)fpas_bootstrap_remove(path);
    return false;
}

static int run(int argc, char **argv)
{
    if (argc != 4 || !argv[1][0] || !argv[2][0] || !argv[3][0]) {
        fputs("Usage: fpas-runtime-source SOURCE OUTPUT IMPORTS\n", stderr);
        return EXIT_FAILURE;
    }
    Compiler *compiler = calloc(1, sizeof(*compiler));
    if (!compiler) {
        fputs("Out of memory\n", stderr);
        return EXIT_FAILURE;
    }
    if (setjmp(compiler->error) != 0) {
        release_compiler(compiler);
        return EXIT_FAILURE;
    }
    parse_program(compiler, argv[1]);
    compile_functions(compiler);
    const FpasProgram program = native_program(compiler);
    bool success = write_runtime_source(&program, argv[2]) && write_import_names(&program, argv[3]);
    release_compiler(compiler);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}

FPAS_BOOTSTRAP_MAIN(run)
