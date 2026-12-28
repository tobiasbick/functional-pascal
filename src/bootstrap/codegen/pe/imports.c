/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#c-calls-from-runtime-routines) */

#include "codegen/pe/imports.h"
#include "codegen/pe/work.h"

bool fpn_pe_imports(FpnCode *code, uint32_t rva, FpnBuffer *out, uint32_t *directory_size)
{
    /* A separate library per symbol gives the largest descriptor and thunk extent. */
    size_t count = code->platform_symbol_count;
    if (count > (FPN_LIMIT - FPN_PE_DESCRIPTOR_BYTES) / FPN_PE_IMPORT_OVERHEAD)
        return false;
    size_t capacity = FPN_PE_DESCRIPTOR_BYTES + count * FPN_PE_IMPORT_OVERHEAD;
    for (size_t i = 0; i < count; ++i) {
        const FpnPlatformSymbol *symbol = &code->platform_symbols[i];
        size_t remaining = FPN_LIMIT - capacity;
        if (symbol->file.length > remaining ||
            symbol->symbol.length > remaining - symbol->file.length) {
            return false;
        }
        capacity += symbol->file.length + symbol->symbol.length;
    }
    fpn_append(out, NULL, capacity);
    size_t written = 0, table_size = 0;
    const FpnPeImportWork work = {code->platform_symbols, count, rva, out->data, capacity, &written, &table_size};
    if (out->failed || !fpn_bootstrap_pe_imports(&work) ||
        written > capacity || table_size > written)
        return false;
    out->length = written;
    *directory_size = (uint32_t)table_size;
    return true;
}
