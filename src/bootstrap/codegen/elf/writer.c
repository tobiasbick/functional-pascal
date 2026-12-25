/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/elf/runtime_object.h"
#include "codegen/work.h"

#include <elf.h>
#include <stdio.h>

bool fpn_emit_executable(FpnCode *code)
{
    FpnBuffer *file = &code->file;
    FpnRuntimeObject runtime = {0};
    bool parsed = fpn_runtime_open(&runtime, code) && fpn_runtime_code(&runtime, code);
    size_t executable_end = file->length;
    fpn_align(file, FPN_PAGE);
    size_t writable = file->length;
    Elf64_Dyn dynamic[FPN_DYNAMIC_COUNT];
    bool placed = parsed && fpn_runtime_data(&runtime, code, dynamic) &&
                  fpn_runtime_relocate(&runtime, code);
    fpn_runtime_close(&runtime);
    if (!placed) {
        fputs("fpas-native: could not link bundled runtime ELF object\n", stderr);
        return false;
    }
    fpn_place_symbol_cache(code, file, 0);
    fpn_place_global_data(code, file, 0);
    fpn_align(file, 8);
    size_t dynamic_start = fpn_append(file, dynamic, sizeof(dynamic));
    if (file->failed || !fpn_patch_fixups(code, 0)) {
        return false;
    }
    const size_t header_size = sizeof(Elf64_Ehdr) + 6 * sizeof(Elf64_Phdr) + sizeof(FPN_ELF_INTERP);
    const uintptr_t layout[] = {executable_end, writable, file->length, dynamic_start, sizeof(dynamic)};
    return fpn_bootstrap_header(layout, sizeof(layout) / sizeof(*layout), file->data, header_size);
}
