/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/elf/runtime_object.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool span(size_t extent, size_t offset, size_t count)
{
    return offset <= extent && count <= extent - offset;
}

static bool add_sections(FpnRuntimeObject *runtime, FpnObjectBytes input, const Elf64_Ehdr *header,
                         size_t *table_index)
{
    size_t base = runtime->section_count;
    size_t total = base + header->e_shnum;
    if (total >= SHN_LORESERVE)
        return false;
    FpnRuntimeSection *sections = realloc(runtime->sections, total * sizeof(*sections));
    if (!sections)
        return false;
    runtime->sections = sections;
    runtime->section_count = total;
    for (size_t i = 0; i < header->e_shnum; ++i) {
        FpnRuntimeSection *entry = &sections[base + i];
        *entry = (FpnRuntimeSection){.bytes = input.bytes, .symbol_base = runtime->symbol_count};
        Elf64_Shdr *section = &entry->input;
        memcpy(section, input.bytes + header->e_shoff + i * sizeof(*section), sizeof(*section));
        if (section->sh_type != SHT_NOBITS && !span(input.length, section->sh_offset, section->sh_size))
            return false;
        if (section->sh_type == SHT_SYMTAB) {
            if (*table_index != SIZE_MAX || section->sh_link >= header->e_shnum)
                return false;
            *table_index = base + i;
            section->sh_link += (uint32_t)base;
        }
        if (section->sh_type == SHT_RELA) {
            if (section->sh_info >= header->e_shnum || section->sh_link >= header->e_shnum ||
                section->sh_entsize != sizeof(Elf64_Rela) || section->sh_size % sizeof(Elf64_Rela) != 0)
                return false;
            section->sh_info += (uint32_t)base;
            section->sh_link += (uint32_t)base;
        }
    }
    return *table_index != SIZE_MAX;
}

static bool add_symbols(FpnRuntimeObject *runtime, size_t section_base, size_t table_index)
{
    const FpnRuntimeSection *entry = &runtime->sections[table_index];
    const Elf64_Shdr *table = &entry->input;
    const Elf64_Shdr *strings = &runtime->sections[table->sh_link].input;
    if (table->sh_entsize != sizeof(Elf64_Sym) || table->sh_size % sizeof(Elf64_Sym) != 0 ||
        strings->sh_type != SHT_STRTAB || strings->sh_size == 0 ||
        entry->bytes[strings->sh_offset + strings->sh_size - 1] != 0)
        return false;
    size_t count = table->sh_size / sizeof(Elf64_Sym);
    size_t base = runtime->symbol_count;
    if (count == 0 || count > FPN_LIMIT / sizeof(FpnRuntimeSymbol) - base)
        return false;
    FpnRuntimeSymbol *symbols = realloc(runtime->symbols, (base + count) * sizeof(*symbols));
    if (!symbols)
        return false;
    runtime->symbols = symbols;
    runtime->symbol_count += count;
    for (size_t i = 0; i < count; ++i) {
        FpnRuntimeSymbol *symbol = &symbols[base + i];
        *symbol = (FpnRuntimeSymbol){0};
        memcpy(&symbol->input, entry->bytes + table->sh_offset + i * sizeof(Elf64_Sym), sizeof(Elf64_Sym));
        if (symbol->input.st_name >= strings->sh_size)
            return false;
        symbol->name = (const char *)entry->bytes + strings->sh_offset + symbol->input.st_name;
        uint16_t section = symbol->input.st_shndx;
        if (section != SHN_UNDEF && section < SHN_LORESERVE) {
            if (section >= runtime->section_count - section_base)
                return false;
            symbol->input.st_shndx = (uint16_t)(section + section_base);
        }
    }
    return true;
}

static bool open_object(FpnRuntimeObject *runtime, FpnObjectBytes input)
{
    Elf64_Ehdr header;
    static const unsigned char identity[] = {ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3,
                                             ELFCLASS64, ELFDATA2LSB, EV_CURRENT};
    if (input.length < sizeof(header))
        return false;
    memcpy(&header, input.bytes, sizeof(header));
    if (memcmp(header.e_ident, identity, sizeof(identity)) != 0 ||
        header.e_type != ET_REL || header.e_machine != FPN_ELF_MACHINE ||
        header.e_shentsize != sizeof(Elf64_Shdr) || header.e_shnum == 0 ||
        !span(input.length, header.e_shoff, header.e_shnum * sizeof(Elf64_Shdr)))
        return false;
    size_t table_index = SIZE_MAX;
    size_t section_base = runtime->section_count;
    return add_sections(runtime, input, &header, &table_index) &&
           add_symbols(runtime, section_base, table_index);
}

typedef struct {
    const char *name;
    size_t index;
} FpnSymbolEntry;

static int compare_symbol_entry(const void *left, const void *right)
{
    const FpnSymbolEntry *a = left, *b = right;
    int cmp = strcmp(a->name, b->name);
    if (cmp != 0)
        return cmp;
    return (a->index > b->index) - (a->index < b->index);
}

static size_t find_definition(const FpnSymbolEntry *defs, size_t count, const char *name)
{
    if (count == 0)
        return 0;
    size_t low = 0, high = count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        if (strcmp(defs[mid].name, name) < 0)
            low = mid + 1;
        else
            high = mid;
    }
    return low < count && strcmp(defs[low].name, name) == 0 ? defs[low].index : 0;
}

static bool scan_relocations(FpnRuntimeObject *runtime, const FpnRuntimeSection *entry,
                             const FpnSymbolEntry *defs, size_t def_count)
{
    const Elf64_Shdr *section = &entry->input;
    if (runtime->sections[section->sh_link].input.sh_type != SHT_SYMTAB)
        return false;
    size_t symbols = runtime->sections[section->sh_link].input.sh_size / sizeof(Elf64_Sym);
    const Elf64_Shdr *target = &runtime->sections[section->sh_info].input;
    if ((target->sh_flags & SHF_ALLOC) == 0)
        return true;
    for (size_t offset = 0; offset < section->sh_size; offset += sizeof(Elf64_Rela)) {
        Elf64_Rela rela;
        memcpy(&rela, entry->bytes + section->sh_offset + offset, sizeof(rela));
        size_t index = ELF64_R_SYM(rela.r_info);
        uint32_t type = ELF64_R_TYPE(rela.r_info);
        if (index >= symbols)
            return false;
        FpnRuntimeSymbol *symbol = &runtime->symbols[entry->symbol_base + index];
        if (fpn_elf_relocation_uses_got(type))
            symbol->needs_got = true;
        if (index == 0 || type == FPN_ELF_RELOC_NONE || symbol->input.st_shndx != SHN_UNDEF)
            continue;
        if (!symbol->external && !symbol->definition) {
            symbol->definition = find_definition(defs, def_count, symbol->name);
            if (!symbol->definition) {
                if (strncmp(symbol->name, "fpas_", 5) == 0 || strncmp(symbol->name, "fpn_", 4) == 0) {
                    fprintf(stderr, "fpas-native: unresolved ELF symbol %s\n", symbol->name);
                    return false;
                }
                symbol->external = true;
                ++runtime->external_count;
            }
        }
        if (type == FPN_ELF_RELOC_ABSOLUTE && symbol->external) {
            if ((target->sh_flags & SHF_WRITE) == 0 || !span(target->sh_size, rela.r_offset, 8))
                return false;
            ++runtime->absolute_count;
        }
    }
    return true;
}

bool fpn_runtime_open(FpnRuntimeObject *runtime, const FpnCode *code)
{
    if (!open_object(runtime, code->runtime))
        return false;
    FpnSymbolEntry *defs = runtime->symbol_count > 1
        ? malloc((runtime->symbol_count - 1) * sizeof(*defs)) : NULL;
    if (runtime->symbol_count > 1 && defs == NULL)
        return false;
    size_t def_count = 0;
    for (size_t i = 1; i < runtime->symbol_count; ++i) {
        const FpnRuntimeSymbol *symbol = &runtime->symbols[i];
        if (symbol->input.st_shndx != SHN_UNDEF && ELF64_ST_BIND(symbol->input.st_info) != STB_LOCAL)
            defs[def_count++] = (FpnSymbolEntry){symbol->name, i};
    }
    if (def_count > 1)
        qsort(defs, def_count, sizeof(*defs), compare_symbol_entry);
    bool ok = true;
    for (size_t i = 0; i < runtime->section_count; ++i) {
        const FpnRuntimeSection *section = &runtime->sections[i];
        if (section->input.sh_type == SHT_RELA && !scan_relocations(runtime, section, defs, def_count)) {
            ok = false;
            break;
        }
    }
    free(defs);
    return ok;
}
