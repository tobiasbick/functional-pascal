/* [Documentation](../../docs/pascal/program-structure/build/bootstrap-source.md#entry-and-state) */

#include "compiler.h"
#include "codegen/compile.h"
#include "platform/entry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compile(const char *source, const char *output, const char *standard_root)
{
    if (!source[0] || !output[0]) {
        fputs("Source and output paths must be nonempty\n", stderr);
        return EXIT_FAILURE;
    }
    Compiler *c = calloc(1, sizeof(*c));
    if (c == NULL) {
        fputs("Out of memory\n", stderr);
        return EXIT_FAILURE;
    }
    c->standard_root = standard_root;
    if (setjmp(c->error) != 0) {
        release_compiler(c);
        return EXIT_FAILURE;
    }
    initialize_prelude(c);
    parse_program(c, source);
    compile_functions(c);
    FpasProgram program = native_program(c);
    if (!fpn_compile_program(&program, output, fpn_bootstrap_objects()))
        fail(c, (Position){0}, "Cannot build the native bootstrap executable: %s", output);
    release_compiler(c);
    return EXIT_SUCCESS;
}

static bool usage(FILE *stream)
{
    return fputs("Usage: fpas-bootstrap [--std-root ROOT] SOURCE OUTPUT\n"
                 "Compile FPAS bootstrap sources to a native x86-64 executable.\n"
                 "OUTPUT must be a new path.\n"
                 "Example:\n"
                 "  fpas-bootstrap --std-root src/fpas/std src/fpas/compiler/bootstrap.fpas .bootstrap/stage1\n",
                 stream) >= 0 && fflush(stream) == 0;
}

static int run(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        return usage(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    int first = 1;
    const char *standard_root = NULL;
    if (argc > first + 1 && strcmp(argv[first], "--std-root") == 0) {
        standard_root = argv[first + 1];
        first += 2;
    }
    if (argc != first + 2 || (standard_root != NULL && standard_root[0] == '\0')) {
        (void)usage(stderr);
        return EXIT_FAILURE;
    }
    return compile(argv[first], argv[first + 1], standard_root);
}

FPAS_BOOTSTRAP_MAIN(run)
