/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/pe/imports.h"
#include "codegen/pe/work.h"

#include <string.h>

static size_t append(FpnBuffer *out, const void *bytes, size_t count)
{
    size_t start = out->length;
    if (out->failed || count > out->capacity - start) {
        out->failed = true;
        return start;
    }
    if (bytes != NULL)
        memcpy(out->data + start, bytes, count);
    out->length += count;
    return start;
}

static void align(FpnBuffer *out, size_t extent)
{
    size_t padding = (extent - out->length % extent) % extent;
    (void)append(out, NULL, padding);
}

static void put_u32(FpnBuffer *out, size_t offset, uint32_t value)
{
    memcpy(out->data + offset, &value, sizeof(value));
}

static void put_u64(FpnBuffer *out, size_t offset, uint64_t value)
{
    memcpy(out->data + offset, &value, sizeof(value));
}

static bool same_file(FpasString left, FpasString right)
{
    if (left.length != right.length) {
        return false;
    }
    for (size_t i = 0; i < left.length; ++i) {
        unsigned char a = (unsigned char)left.bytes[i], b = (unsigned char)right.bytes[i];
        if ((a >= 'A' && a <= 'Z' ? a + 32 : a) != (b >= 'A' && b <= 'Z' ? b + 32 : b)) {
            return false;
        }
    }
    return true;
}

/* Return whether symbol is the first platform symbol of its library. */
static bool first_of_library(const FpnPeImportWork *work, size_t symbol)
{
    for (size_t i = 0; i < symbol; ++i) {
        if (same_file(work->symbols[i].file, work->symbols[symbol].file)) {
            return false;
        }
    }
    return true;
}

bool fpn_bootstrap_pe_imports(const FpnPeImportWork *work)
{
    FpnBuffer buffer = {.data = work->output, .capacity = work->capacity};
    FpnBuffer *out = &buffer;
    size_t rva = work->rva;
    size_t libraries = 0;
    for (size_t i = 0; i < work->count; ++i) {
        libraries += first_of_library(work, i);
    }
    if (libraries >= FPN_LIMIT / FPN_PE_DESCRIPTOR_BYTES) {
        return false;
    }
    size_t table = (libraries + 1) * FPN_PE_DESCRIPTOR_BYTES;
    append(out, NULL, table);
    *work->directory_size = table;

    size_t descriptor = 0;
    for (size_t first = 0; first < work->count; ++first) {
        if (!first_of_library(work, first)) {
            continue;
        }
        FpasString file = work->symbols[first].file;
        size_t count = 0;
        for (size_t i = first; i < work->count; ++i) {
            count += same_file(work->symbols[i].file, file);
        }
        align(out, FPN_PE_THUNK_BYTES);
        size_t lookup = append(out, NULL, (count + 1) * FPN_PE_THUNK_BYTES);
        size_t address = append(out, NULL, (count + 1) * FPN_PE_THUNK_BYTES);
        size_t slot = 0;
        for (size_t i = first; i < work->count && !out->failed; ++i) {
            FpnPlatformSymbol *symbol = &work->symbols[i];
            if (!same_file(symbol->file, file)) {
                continue;
            }
            align(out, 2);
            size_t hint = append(out, NULL, 2);
            append(out, symbol->symbol.bytes, symbol->symbol.length);
            append(out, "", 1);
            if (out->failed) {
                return false;
            }
            put_u64(out, lookup + slot * FPN_PE_THUNK_BYTES, rva + (uint64_t)hint);
            put_u64(out, address + slot * FPN_PE_THUNK_BYTES, rva + (uint64_t)hint);
            symbol->slot = rva + address + slot * FPN_PE_THUNK_BYTES;
            ++slot;
        }
        size_t name = append(out, file.bytes, file.length);
        append(out, "", 1);
        if (out->failed) {
            return false;
        }
        put_u32(out, descriptor, (uint32_t)(rva + lookup));
        put_u32(out, descriptor + 12, (uint32_t)(rva + name));
        put_u32(out, descriptor + 16, (uint32_t)(rva + address));
        descriptor += FPN_PE_DESCRIPTOR_BYTES;
    }
    *work->written = out->length;
    return !out->failed;
}
