/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md#source-and-tests) */

#include "codegen/pe/work.h"
#include "codegen/work.h"

#include <string.h>

#include "codegen/pe/coff.h"

enum { PE_OFFSET = 128, OPTIONAL_SIZE = 240, SECTION_SIZE = 40, FILE_ALIGN = 512, PE_SECTIONS = 5 };

static void put_u16(uint8_t *bytes, uint16_t value)
{
    memcpy(bytes, &value, sizeof(value));
}

static void put_u32(uint8_t *bytes, uint32_t value)
{
    memcpy(bytes, &value, sizeof(value));
}

static void put_u64(uint8_t *bytes, uint64_t value)
{
    memcpy(bytes, &value, sizeof(value));
}

static void directory(uint8_t *optional, size_t index, uintptr_t rva, uintptr_t size)
{
    if (size != 0) {
        put_u32(optional + 112 + index * 8, (uint32_t)rva);
        put_u32(optional + 116 + index * 8, (uint32_t)size);
    }
}

static void optional_header(uint8_t *out, const uintptr_t *layout, uint32_t text, uint32_t data)
{
    put_u16(out, 0x20b);
    put_u32(out + 4, text);
    put_u32(out + 8, data);
    put_u32(out + 16, FPN_PE_TEXT_RVA + FPN_CODE);
    put_u32(out + 20, FPN_PE_TEXT_RVA);
    put_u64(out + 24, FPN_PE_BASE);
    put_u32(out + 32, FPN_PAGE);
    put_u32(out + 36, FILE_ALIGN);
    put_u16(out + 40, 6);
    put_u16(out + 48, 6);
    put_u32(out + 56, (uint32_t)layout[1]);
    put_u32(out + 60, (uint32_t)layout[0]);
    put_u16(out + 68, 3); /* Console. */
    put_u16(out + 70, 0x8160); /* High entropy, dynamic base, NX, terminal server aware. */
    /* Reserve room for recursive frames with inline objects. Commit one page initially. */
    put_u64(out + 72, UINT64_C(0x800000));
    put_u64(out + 80, UINT64_C(0x1000));
    put_u64(out + 88, UINT64_C(0x100000));
    put_u64(out + 96, UINT64_C(0x1000));
    put_u32(out + 108, 16);
}

bool fpn_bootstrap_header(const uintptr_t *layout, size_t count, uint8_t *out, size_t length)
{
    if (count != 3 + PE_SECTIONS * 4 || length < PE_OFFSET + 24 + OPTIONAL_SIZE + PE_SECTIONS * SECTION_SIZE)
        return false;
    memcpy(out, "MZ", 2);
    put_u32(out + 0x3c, PE_OFFSET);
    uint8_t *pe = out + PE_OFFSET;
    memcpy(pe, "PE", 2);
    put_u16(pe + 4, FPN_PE_MACHINE);
    put_u16(pe + 6, PE_SECTIONS);
    put_u16(pe + 20, OPTIONAL_SIZE);
    put_u16(pe + 22, 0x22); /* Executable, large address aware. */

    static const char names[PE_SECTIONS][8] = {".fpas", ".rdata", ".data", ".pdata", ".reloc"};
    static const uint32_t flags[PE_SECTIONS] = {0x60000020, 0x40000040, 0xc0000040, 0x40000040, 0x42000040};
    uint32_t data_size = 0;
    for (size_t i = 0; i < PE_SECTIONS; ++i) {
        const uintptr_t *words = layout + 3 + i * 4;
        uint8_t *section = pe + 24 + OPTIONAL_SIZE + i * SECTION_SIZE;
        memcpy(section, names[i], sizeof(names[i]));
        for (size_t field = 0; field < 4; ++field)
            put_u32(section + 8 + field * 4, (uint32_t)words[field]);
        put_u32(section + 36, flags[i]);
        if (i != 0)
            data_size += (uint32_t)words[2];
    }
    uint8_t *optional = pe + 24;
    optional_header(optional, layout, (uint32_t)layout[5], data_size);
    directory(optional, 1, layout[12], layout[2]);
    directory(optional, 3, layout[16], layout[15]);
    directory(optional, 5, layout[20], layout[19]);
    return true;
}

bool fpn_bootstrap_base_relocations(const FpnBaseRelocationWork *work)
{
    const uint32_t *addresses = (const uint32_t *)work->sites;
    size_t length = 0;
    for (size_t first = 0; first < work->count;) {
        uint32_t page = addresses[first] & ~(uint32_t)(FPN_PAGE - 1);
        size_t end = first + 1;
        while (end < work->count && addresses[end] - page < FPN_PAGE)
            ++end;
        size_t bytes = ((end - first + 1) & ~(size_t)1) * 2 + 8;
        if (bytes > work->capacity - length)
            return false;
        put_u32(work->output + length, page);
        put_u32(work->output + length + 4, (uint32_t)bytes);
        for (size_t i = first; i < end; ++i) {
            uint16_t entry = (uint16_t)(UINT16_C(0xa000) | (addresses[i] - page));
            put_u16(work->output + length + 8 + (i - first) * 2, entry);
        }
        length += bytes;
        first = end;
    }
    *work->written = length;
    return true;
}
