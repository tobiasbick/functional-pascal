/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool split_objects(FpnObjectBytes bundle, FpnObjectBytes *runtime, FpnObjectBytes *map)
{
    uint64_t runtime_size;
    if (bundle.bytes == NULL || bundle.length < sizeof(runtime_size) || bundle.length > FPN_LIMIT)
        return false;
    memcpy(&runtime_size, bundle.bytes, sizeof(runtime_size));
    size_t payload = bundle.length - sizeof(runtime_size);
    if (runtime_size == 0 || runtime_size > payload)
        return false;
    const uint8_t *start = bundle.bytes + sizeof(runtime_size);
    *runtime = (FpnObjectBytes){start, (size_t)runtime_size};
    *map = (FpnObjectBytes){start + runtime_size, payload - (size_t)runtime_size};
    return true;
}

bool fpn_compile_program(const FpasProgram *program, const char *output, FpnObjectBytes objects)
{
    FpnCode code = {.program = program};
    if (!split_objects(objects, &code.runtime, &code.map)) {
        fputs("fpas-native: invalid bundled native objects\n", stderr);
        return false;
    }
    bool ok = fpn_generate(&code);
    if (ok && code.includes_objects) {
        /* The program reads the bundle through a length word followed by the bundle bytes. */
        const uint64_t length = objects.length;
        fpn_align(&code.file, 8);
        code.object_offset = fpn_append(&code.file, &length, sizeof(length));
        fpn_append(&code.file, objects.bytes, objects.length);
    }
    ok = ok && !code.file.failed && fpn_emit_executable(&code) &&
         !code.file.failed && fpn_write_executable(output, &code.file);
    free(code.file.data);
    free(code.fixups);
    free(code.strings);
    free(code.libraries);
    free(code.graphs);
    free(code.comparison_kinds);
    free(code.functions);
    free(code.instructions);
    free(code.callbacks);
    free(code.platform_symbols);
    return ok;
}
