/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md#c-calls-from-runtime-routines) */

#include "codegen/image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool same(FpasString left, FpasString right)
{
    return left.length == right.length && memcmp(left.bytes, right.bytes, left.length) == 0;
}

/* Return the first file of library for the target system, or false when it lists none. */
static bool target_file(const FpasProgram *program, uint32_t library, FpasString *file)
{
    const FpasCLibrary *entry = &program->c_libraries[library];
    for (uint32_t index = 0; index < entry->file_count; ++index) {
        if (entry->files[index].os == FPN_TARGET_OS_ID) {
            *file = program->strings[entry->files[index].file];
            return true;
        }
    }
    return false;
}

bool fpn_platform_symbol(FpnCode *code, uint32_t import, size_t *index)
{
    const FpasCImport *entry = &code->program->c_imports[import];
    FpasString file;
    if (!target_file(code->program, entry->library, &file)) {
        fprintf(stderr, "fpas-native: C library %.*s has no file for " FPN_TARGET_OS_NAME "\n",
                (int)code->program->strings[code->program->c_libraries[entry->library].name].length,
                code->program->strings[code->program->c_libraries[entry->library].name].bytes);
        return false;
    }
    return fpn_platform_binding(code, file, code->program->strings[entry->symbol], index);
}

bool fpn_platform_binding(FpnCode *code, FpasString file, FpasString symbol, size_t *index)
{
    for (size_t i = 0; i < code->platform_symbol_count; ++i) {
        if (same(code->platform_symbols[i].file, file) && same(code->platform_symbols[i].symbol, symbol)) {
            *index = i;
            return true;
        }
    }
    if (code->platform_symbol_count == code->platform_symbol_capacity) {
        size_t capacity = code->platform_symbol_capacity == 0 ? 16 : code->platform_symbol_capacity * 2;
        if (capacity > FPN_LIMIT / sizeof(*code->platform_symbols)) {
            return false;
        }
        FpnPlatformSymbol *grown = realloc(code->platform_symbols, capacity * sizeof(*grown));
        if (grown == NULL) {
            return false;
        }
        code->platform_symbols = grown;
        code->platform_symbol_capacity = capacity;
    }
    *index = code->platform_symbol_count++;
    code->platform_symbols[*index] = (FpnPlatformSymbol){file, symbol, 0};
    return true;
}
