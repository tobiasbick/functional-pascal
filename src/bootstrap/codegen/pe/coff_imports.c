/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#c-calls-from-runtime-routines) */

#include "codegen/pe/coff.h"

#include <stdio.h>
#include <string.h>

/* Find the library of name in the bundled import map, whose lines read "symbol library". */
static bool library_for(FpnObjectBytes map, const char *name, FpasString *library)
{
    const size_t length = strlen(name);
    const uint8_t *line = map.bytes, *end = map.bytes + map.length;
    while (line < end && *line != 0) {
        const uint8_t *stop = memchr(line, '\n', (size_t)(end - line));
        if (stop == NULL)
            stop = end;
        const uint8_t *line_end = stop > line && stop[-1] == '\r' ? stop - 1 : stop;
        if ((size_t)(line_end - line) > length + 1 && line[length] == ' ' && memcmp(line, name, length) == 0) {
            *library = (FpasString){.bytes = (const char *)line + length + 1,
                                    .length = (size_t)(line_end - line) - length - 1};
            return true;
        }
        line = stop == end ? end : stop + 1;
    }
    return false;
}

bool fpn_coff_import(FpnCode *code, const char *name, size_t *index, bool *indirect)
{
    *indirect = strncmp(name, "__imp_", 6) == 0;
    const char *symbol = name + (*indirect ? 6 : 0);
    FpasString file;
    if (!library_for(code->map, symbol, &file)) {
        fprintf(stderr, "fpas-native: unresolved COFF symbol %s\n", name);
        return false;
    }
    return fpn_platform_binding(code, file, (FpasString){.bytes = symbol, .length = strlen(symbol)}, index);
}
