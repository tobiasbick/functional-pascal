/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/pe/coff.h"
#include "codegen/pe/imports.h"
#include "codegen/pe/work.h"
#include "codegen/work.h"

#include <stdio.h>
#include <stdlib.h>

enum { PE_OFFSET = 128, OPTIONAL_SIZE = 240, SECTION_SIZE = 40, FILE_ALIGN = 512 };
enum { PE_SECTIONS = 5, HEADER_WORDS = 3, SECTION_WORDS = 4 };

static uint32_t next_page(size_t address)
{
    return (uint32_t)((address + FPN_PAGE - 1) & ~(size_t)(FPN_PAGE - 1));
}

static int compare_addresses(const void *left, const void *right)
{
    uint32_t first = fpn_coff_u32(left), second = fpn_coff_u32(right);
    return first < second ? -1 : first != second;
}

static bool write_base_relocations(FpnBuffer *relocations, FpnBuffer *sites)
{
    size_t count = sites->length / sizeof(uint32_t);
    if (count == 0)
        return true;
    qsort(sites->data, count, sizeof(uint32_t), compare_addresses);
    size_t capacity = count > FPN_LIMIT / 12 ? FPN_LIMIT : count * 12;
    fpn_append(relocations, NULL, capacity);
    size_t written = 0;
    const FpnBaseRelocationWork work = {sites->data, count, relocations->data, capacity, &written};
    if (relocations->failed || !fpn_bootstrap_base_relocations(&work) ||
        written > capacity)
        return false;
    relocations->length = written;
    return true;
}

typedef struct {
    const FpnBuffer *contents;
    uint32_t rva;
} PeSection;

static bool assemble(FpnCode *code, const PeSection sections[PE_SECTIONS], uint32_t imports)
{
    FpnBuffer out = {0};
    fpn_append(&out, NULL, PE_OFFSET + 24 + OPTIONAL_SIZE + PE_SECTIONS * SECTION_SIZE);
    fpn_align(&out, FILE_ALIGN);
    uint32_t headers = (uint32_t)out.length;
    const PeSection *last = &sections[PE_SECTIONS - 1];
    uint32_t image_size = next_page(last->rva + last->contents->length);
    uintptr_t layout[HEADER_WORDS + PE_SECTIONS * SECTION_WORDS] = {headers, image_size, imports};
    for (size_t i = 0; i < PE_SECTIONS && !out.failed; ++i) {
        const PeSection *section = &sections[i];
        size_t raw = out.length;
        fpn_append(&out, section->contents->data, section->contents->length);
        fpn_align(&out, FILE_ALIGN);
        uintptr_t *words = layout + HEADER_WORDS + i * SECTION_WORDS;
        words[0] = section->contents->length;
        words[1] = section->rva;
        words[2] = out.length - raw;
        words[3] = raw;
    }
    if (out.failed || !fpn_bootstrap_header(layout, sizeof(layout) / sizeof(*layout), out.data, headers)) {
        free(out.data);
        return false;
    }
    free(code->file.data);
    code->file = out;
    return true;
}

static bool link_executable(FpnCoff *link, FpnCode *code, FpnBuffer *readonly, FpnBuffer *data, FpnBuffer *unwind,
                            FpnBuffer *bases, FpnBuffer *relocations)
{
    if (!fpn_coff_open(link, code) || !fpn_coff_code(link, code))
        return false;

    const uint32_t readonly_rva = next_page(FPN_PE_TEXT_RVA + code->file.length);
    if (!fpn_coff_place(link, COFF_READONLY, readonly, readonly_rva))
        return false;
    const uint32_t data_rva = next_page(readonly_rva + readonly->length);
    uint32_t imports;
    if (!fpn_pe_imports(code, data_rva, data, &imports) || !fpn_coff_place(link, COFF_DATA, data, data_rva))
        return false;
    fpn_place_symbol_cache(code, data, data_rva);
    fpn_place_global_data(code, data, data_rva);

    const uint32_t unwind_rva = next_page(data_rva + data->length);
    FpnBuffer *groups[] = {NULL, &code->file, readonly, data, unwind};
    if (data->failed || !fpn_coff_place(link, COFF_UNWIND, unwind, unwind_rva) ||
        unwind->length % 12u != 0 ||
        !fpn_coff_relocate(link, code, groups, bases) ||
        !fpn_patch_fixups(code, FPN_PE_TEXT_RVA) ||
        !write_base_relocations(relocations, bases))
        return false;
    if (unwind->length != 0)
        qsort(unwind->data, unwind->length / 12u, 12u, compare_addresses);

    const PeSection sections[PE_SECTIONS] = {
        {&code->file, FPN_PE_TEXT_RVA},
        {readonly, readonly_rva},
        {data, data_rva},
        {unwind, unwind_rva},
        {relocations, next_page(unwind_rva + unwind->length)}
    };
    return assemble(code, sections, imports);
}

bool fpn_emit_executable(FpnCode *code)
{
    FpnCoff link = {0};
    FpnBuffer readonly = {0}, data = {0}, unwind = {0}, bases = {0}, relocations = {0};
    bool ok = link_executable(&link, code, &readonly, &data, &unwind, &bases, &relocations);
    if (!ok)
        fputs("fpas-native: could not link native PE objects\n", stderr);
    fpn_coff_close(&link);
    free(readonly.data);
    free(data.data);
    free(unwind.data);
    free(bases.data);
    free(relocations.data);
    return ok;
}
