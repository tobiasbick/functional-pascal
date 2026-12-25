/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/pe/coff.h"
#include "codegen/work.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const FpnCoffDefinition *lookup(const FpnCoff *link, const char *name)
{
    size_t left = 0, right = link->definition_count;
    while (left < right) {
        size_t mid = left + (right - left) / 2;
        if (strcmp(link->definitions[mid].symbol->name, name) < 0)
            left = mid + 1;
        else
            right = mid;
    }
    return left < link->definition_count && strcmp(link->definitions[left].symbol->name, name) == 0 ?
        &link->definitions[left] : NULL;
}

bool fpn_coff_image_base(const FpnCoffSymbol *symbol)
{
    return symbol->section == 0 && strcmp(symbol->name, "__ImageBase") == 0;
}

static size_t append_common(FpnCoff *link, FpnPlacementSection *sections, size_t count)
{
    const char *previous = NULL;
    for (size_t i = 0; i < link->definition_count; ++i) {
        FpnCoffSymbol *symbol = link->definitions[i].symbol;
        if (previous && strcmp(previous, symbol->name) == 0)
            continue;
        previous = symbol->name;
        if (symbol->section != 0)
            continue;
        uint32_t align = 1;
        while (align < symbol->value && align < 16)
            align *= 2;
        sections[count++] = (FpnPlacementSection){align, NULL, symbol->value, NULL, &symbol->common_rva, 0};
    }
    return count;
}

bool fpn_coff_place(FpnCoff *link, FpnCoffGroup group, FpnBuffer *data, uint32_t base)
{
    size_t capacity = group == COFF_DATA ? link->definition_count : 0;
    for (size_t i = 0; i < link->count; ++i) {
        if (link->objects[i].section_count > SIZE_MAX - capacity)
            return false;
        capacity += link->objects[i].section_count;
    }
    if (capacity == 0)
        return !data->failed;
    if (capacity > SIZE_MAX / sizeof(FpnPlacementSection))
        return false;
    FpnPlacementSection *sections = malloc(capacity * sizeof(*sections));
    if (sections == NULL)
        return false;
    size_t count = 0;
    for (size_t i = 0; i < link->count; ++i) {
        FpnCoffObject *object = &link->objects[i];
        for (size_t j = 0; j < object->section_count; ++j) {
            FpnCoffSection *section = &object->sections[j];
            if (section->group != group)
                continue;
            const uint8_t *bytes = section->body ? object->input.bytes + section->body : NULL;
            sections[count++] = (FpnPlacementSection){section->alignment, bytes, section->size,
                                                      &section->output, &section->rva, 0};
        }
    }
    if (group == COFF_DATA)
        count = append_common(link, sections, count);
    bool ok = fpn_place_sections(data, sections, count, base);
    free(sections);
    return ok;
}

static bool scan_symbol(const FpnCoff *link, FpnCode *code, FpnCoffSymbol *symbol)
{
    if (!symbol->name)
        return false;
    if (symbol->section != 0 || symbol->definition || symbol->imported || fpn_coff_image_base(symbol))
        return true;
    symbol->definition = lookup(link, symbol->name);
    if (symbol->definition)
        return true;
    if (!fpn_coff_import(code, symbol->name, &symbol->import_index, &symbol->indirect))
        return false;
    symbol->imported = true;
    if (!symbol->indirect) {
        const uint8_t jump[] = {0xff, 0x25, 0, 0, 0, 0}; /* jmp [rip + IAT slot] */
        symbol->jump = FPN_PE_TEXT_RVA + (uint32_t)fpn_append(&code->file, jump, sizeof(jump));
    }
    return !code->file.failed;
}

FpnCoffSymbol *fpn_coff_relocation_symbol(const FpnCoffObject *object, const uint8_t *relocation)
{
    uint32_t index = fpn_coff_u32(relocation + 4);
    if (index >= object->symbol_count)
        return NULL;
    FpnCoffSymbol *symbol = &object->symbols[index];
    if (symbol->storage == 105 && !(symbol->definition && symbol->definition->symbol->section > 0))
        return symbol->weak < object->symbol_count ? &object->symbols[symbol->weak] : NULL;
    return symbol;
}

bool fpn_coff_code(FpnCoff *link, FpnCode *code)
{
    if (!fpn_coff_place(link, COFF_TEXT, &code->file, FPN_PE_TEXT_RVA))
        return false;
    for (size_t i = 0; i < link->count; ++i) {
        FpnCoffObject *object = &link->objects[i];
        for (size_t j = 0; j < object->section_count; ++j) {
            const FpnCoffSection *section = &object->sections[j];
            if (section->group == COFF_IGNORE)
                continue;
            for (size_t k = 0; k < section->count; ++k) {
                const uint8_t *record = object->input.bytes + section->relocations + k * COFF_RELOCATION;
                if (fpn_coff_u16(record + 8) == 0)
                    continue;
                uint32_t index = fpn_coff_u32(record + 4);
                if (index < object->symbol_count) {
                    FpnCoffSymbol *named = &object->symbols[index];
                    const FpnCoffDefinition *strong = named->storage == 105 && named->name ?
                        lookup(link, named->name) : NULL;
                    if (strong && strong->symbol->section > 0)
                        named->definition = strong;
                }
                FpnCoffSymbol *symbol = fpn_coff_relocation_symbol(object, record);
                if (!symbol || !scan_symbol(link, code, symbol))
                    return false;
            }
        }
    }
    return true;
}

bool fpn_coff_local_address(const FpnCoffObject *object, const FpnCoffSymbol *symbol, uint32_t *rva)
{
    if (symbol->common_rva) {
        *rva = symbol->common_rva;
        return true;
    }
    if (symbol->section <= 0 || (size_t)symbol->section > object->section_count)
        return false;
    const FpnCoffSection *section = &object->sections[symbol->section - 1];
    if (section->group == COFF_IGNORE || symbol->value > section->size)
        return false;
    *rva = section->rva + symbol->value;
    return true;
}

static bool bind_runtime(const FpnCoff *link, FpnCode *code)
{
#define IMPORT_NAME(name) "fpn_" #name,
    static const char *const names[] = {FPN_RUNTIME_IMPORTS(IMPORT_NAME)
        "__security_init_cookie", "__isa_available_init"};
#undef IMPORT_NAME
    for (size_t i = 0; i < FPN_IMPORT_COUNT; ++i) {
        const FpnCoffDefinition *found = lookup(link, names[i]);
        uint32_t rva;
        if (!found || !fpn_coff_local_address(found->object, found->symbol, &rva)) {
            fprintf(stderr, "fpas-native: missing COFF entry %s\n", names[i]);
            return false;
        }
        code->import_slots[i] = rva;
    }
    return true;
}

bool fpn_coff_relocate(const FpnCoff *link, FpnCode *code, FpnBuffer *groups[COFF_UNWIND + 1], FpnBuffer *bases)
{
    size_t entries = 0;
    for (size_t i = 0; i < link->count; ++i) {
        const FpnCoffObject *object = &link->objects[i];
        for (size_t j = 0; j < object->section_count; ++j) {
            const FpnCoffSection *section = &object->sections[j];
            if (section->group != COFF_IGNORE) {
                size_t room = FPN_LIMIT / sizeof(uint32_t) - entries;
                entries += section->count < room ? section->count : room;
            }
        }
    }
    fpn_append(bases, NULL, entries * sizeof(uint32_t));
    if (bases->failed)
        return false;
    bases->length = 0;
    const FpnCoffRelocateWork work = {link, groups, code->platform_symbols, code->platform_symbol_count, bases, code};
    return fpn_bootstrap_coff_relocations(&work) && bind_runtime(link, code);
}
