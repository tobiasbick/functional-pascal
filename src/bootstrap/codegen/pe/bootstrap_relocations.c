/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/pe/coff.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { COFF_ADDR64 = 1, COFF_RVA32 = 3, COFF_REL32 = 4, COFF_REL32_5 = 9 };

static bool address(const FpnCode *code, const FpnCoffObject *object, const FpnCoffSymbol *symbol,
                    uint32_t *rva)
{
    if (symbol->definition)
        return fpn_coff_local_address(symbol->definition->object, symbol->definition->symbol, rva);
    if (symbol->imported) {
        *rva = symbol->indirect ? (uint32_t)code->platform_symbols[symbol->import_index].slot : symbol->jump;
        return true;
    }
    if (fpn_coff_image_base(symbol)) {
        *rva = 0;
        return true;
    }
    return fpn_coff_local_address(object, symbol, rva);
}

static bool relocate(const FpnCode *code, const FpnCoffObject *object, const FpnCoffSection *section,
                     const uint8_t *record, FpnBuffer *buffer, FpnBuffer *bases)
{
    uint16_t operation = fpn_coff_u16(record + 8);
    if (operation == 0)
        return true;
    uint32_t offset = fpn_coff_u32(record);
    size_t width = operation == COFF_ADDR64 ? 8u : 4u;
    FpnCoffSymbol *symbol = fpn_coff_relocation_symbol(object, record);
    uint32_t destination = 0;
    if (offset > section->size || width > section->size - offset || !symbol ||
        !address(code, object, symbol, &destination))
        return false;
    uint8_t *site = buffer->data + section->output + offset;
    uint32_t rva = section->rva + offset;
    if (operation == COFF_ADDR64) {
        uint64_t value;
        memcpy(&value, site, sizeof(value));
        value += FPN_PE_BASE + destination;
        memcpy(site, &value, sizeof(value));
        fpn_append(bases, &rva, sizeof(rva));
        return !bases->failed;
    }
    if (operation == COFF_RVA32) {
        uint64_t value = (uint64_t)fpn_coff_u32(site) + destination;
        if (value > UINT32_MAX)
            return false;
        uint32_t word = (uint32_t)value;
        memcpy(site, &word, sizeof(word));
        return true;
    }
    if (operation < COFF_REL32 || operation > COFF_REL32_5)
        return false;
    int32_t addend;
    memcpy(&addend, site, sizeof(addend));
    int64_t delta = (int64_t)destination + addend - (int64_t)rva - operation;
    if (delta < INT32_MIN || delta > INT32_MAX)
        return false;
    int32_t displacement = (int32_t)delta;
    memcpy(site, &displacement, sizeof(displacement));
    return true;
}

bool fpn_bootstrap_coff_relocations(const FpnCoffRelocateWork *work)
{
    const FpnCoff *link = work->link;
    FpnCode *code = work->bootstrap;
    FpnBuffer *const *groups = work->groups;
    FpnBuffer *bases = work->bases;
    for (size_t i = 0; i < link->count; ++i) {
        const FpnCoffObject *object = &link->objects[i];
        for (size_t j = 0; j < object->symbol_count; ++j) {
            const FpnCoffSymbol *symbol = &object->symbols[j];
            if (symbol->jump != 0) {
                if (symbol->jump < FPN_PE_TEXT_RVA)
                    return false;
                size_t offset = symbol->jump - FPN_PE_TEXT_RVA;
                int64_t delta64 = (int64_t)code->platform_symbols[symbol->import_index].slot -
                                  ((int64_t)symbol->jump + 6);
                if (delta64 < INT32_MIN || delta64 > INT32_MAX ||
                    offset > code->file.length || code->file.length - offset < 6u)
                    return false;
                int32_t delta = (int32_t)delta64;
                memcpy(code->file.data + offset + 2u, &delta, sizeof(delta));
            }
        }
        for (size_t j = 0; j < object->section_count; ++j) {
            const FpnCoffSection *section = &object->sections[j];
            if (section->group == COFF_IGNORE)
                continue;
            FpnBuffer *buffer = groups[section->group];
            for (size_t k = 0; k < section->count; ++k) {
                const uint8_t *record = object->input.bytes + section->relocations + k * COFF_RELOCATION;
                if (!relocate(code, object, section, record, buffer, bases)) {
                    FpnCoffSymbol *symbol = fpn_coff_relocation_symbol(object, record);
                    fprintf(stderr, "fpas-native: cannot relocate COFF section %zu, type %u, symbol %s\n",
                            j + 1, fpn_coff_u16(record + 8), symbol && symbol->name ? symbol->name : "?");
                    return false;
                }
            }
        }
    }
    return true;
}
