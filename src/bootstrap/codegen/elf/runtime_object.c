/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/elf/runtime_object.h"
#include "codegen/work.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IMPORT_NAME(name) "fpn_" #name,
static const char *const imports[] = {FPN_RUNTIME_IMPORTS(IMPORT_NAME)};
#undef IMPORT_NAME

static bool place_sections(FpnRuntimeObject *runtime, FpnCode *code, bool writable)
{
    FpnPlacementSection *sections = malloc(runtime->section_count * sizeof(*sections));
    if (sections == NULL)
        return false;
    size_t count = 0;
    for (size_t i = 0; i < runtime->section_count; ++i) {
        FpnRuntimeSection *section = &runtime->sections[i];
        const Elf64_Shdr *input = &section->input;
        if ((input->sh_flags & SHF_ALLOC) == 0 || ((input->sh_flags & SHF_WRITE) != 0) != writable ||
            input->sh_type == SHT_NOTE) {
            continue;
        }
        size_t alignment = input->sh_addralign == 0 ? 1 : input->sh_addralign;
        if (alignment > FPN_PAGE || (alignment & (alignment - 1)) != 0 ||
            (input->sh_flags & SHF_TLS) != 0 || (writable && (input->sh_flags & SHF_EXECINSTR) != 0) ||
            (input->sh_type != SHT_PROGBITS && input->sh_type != SHT_NOBITS)) {
            free(sections);
            return false;
        }
        const uint8_t *bytes = input->sh_type == SHT_NOBITS ? NULL : section->bytes + input->sh_offset;
        sections[count++] = (FpnPlacementSection){alignment, bytes, input->sh_size, &section->output, NULL, 0};
    }
    bool ok = fpn_place_sections(&code->file, sections, count, 0);
    free(sections);
    return ok;
}

size_t fpn_runtime_symbol_offset(const FpnRuntimeObject *runtime, const FpnRuntimeSymbol *symbol)
{
    if (symbol->definition) symbol = &runtime->symbols[symbol->definition];
    size_t index = symbol->input.st_shndx;
    if (index == SHN_UNDEF || index >= runtime->section_count) {
        return 0;
    }
    const FpnRuntimeSection *section = &runtime->sections[index];
    return section->output == 0 || symbol->input.st_value > section->input.sh_size ?
           0 : section->output + symbol->input.st_value;
}

bool fpn_runtime_code(FpnRuntimeObject *runtime, FpnCode *code)
{
    if (!place_sections(runtime, code, false)) {
        return false;
    }
    for (size_t i = 1; i < runtime->symbol_count; ++i) {
        FpnRuntimeSymbol *symbol = &runtime->symbols[i];
        if (symbol->external) {
            symbol->jump = fpn_elf_external_jump(&code->file);
        }
        if (ELF64_ST_TYPE(symbol->input.st_info) == STT_FUNC) {
            for (size_t j = 0; j < FPN_IMPORT_COUNT; ++j) {
                if (strcmp(symbol->name, imports[j]) == 0) {
                    code->import_slots[j] = fpn_runtime_symbol_offset(runtime, symbol);
                }
            }
        }
    }
    return !code->file.failed;
}

const FpnRuntimeSymbol *fpn_runtime_external(const FpnRuntimeObject *runtime, FpasString name)
{
    for (size_t i = 1; i < runtime->symbol_count; ++i) {
        const FpnRuntimeSymbol *symbol = &runtime->symbols[i];
        if (symbol->external && strlen(symbol->name) == name.length &&
            memcmp(symbol->name, name.bytes, name.length) == 0) {
            return symbol;
        }
    }
    return NULL;
}

static bool same_file(FpasString file, const char *name)
{
    size_t length = strlen(name);
    return file.bytes != NULL && file.length == length && memcmp(file.bytes, name, length) == 0;
}

static bool loaded_library(FpasString file)
{
    return same_file(file, FPN_ELF_LIBC) || same_file(file, FPN_ELF_LIBM) ||
           same_file(file, FPN_ELF_LIBSSL) || same_file(file, FPN_ELF_LIBCRYPTO);
}

/* Give each platform symbol a GOT slot. Share the slot of a runtime import with the same name and
 * count the symbols that need their own dynamic entry. */
static bool place_platform_slots(const FpnRuntimeObject *runtime, FpnCode *code, size_t *extra)
{
    *extra = 0;
    for (size_t i = 0; i < code->platform_symbol_count; ++i) {
        FpnPlatformSymbol *symbol = &code->platform_symbols[i];
        if (!loaded_library(symbol->file)) {
            fprintf(stderr,
                    "fpas-native: a runtime routine can bind C symbols only from %s, %s, %s, or %s\n",
                    FPN_ELF_LIBC, FPN_ELF_LIBM, FPN_ELF_LIBSSL, FPN_ELF_LIBCRYPTO);
            return false;
        }
        const FpnRuntimeSymbol *shared = fpn_runtime_external(runtime, symbol->symbol);
        if (shared != NULL) {
            symbol->slot = shared->got;
        } else {
            symbol->slot = fpn_append(&code->file, NULL, sizeof(uint64_t));
            ++*extra;
        }
    }
    return !code->file.failed;
}

bool fpn_runtime_data(FpnRuntimeObject *runtime, FpnCode *code, Elf64_Dyn dynamic[FPN_DYNAMIC_COUNT])
{
    FpnBuffer *file = &code->file;
    if (!place_sections(runtime, code, true) || runtime->external_count == 0) {
        return false;
    }
    fpn_align(file, 8);
    for (size_t i = 1; i < runtime->symbol_count; ++i) {
        FpnRuntimeSymbol *symbol = &runtime->symbols[i];
        size_t address = fpn_runtime_symbol_offset(runtime, symbol);
        if (symbol->needs_got || symbol->external) {
            uint64_t value = address == 0 ? 0 : FPN_BASE + address;
            symbol->got = fpn_append(file, &value, sizeof(value));
        }
    }
    size_t extra = 0;
    if (file->failed || !place_platform_slots(runtime, code, &extra)) {
        return false;
    }
    return fpn_bootstrap_elf_loader(runtime, code, extra, dynamic);
}

bool fpn_runtime_relocate(const FpnRuntimeObject *runtime, FpnCode *code)
{
    const FpnElfRelocateWork work = {runtime, code->file.data, code->file.length};
    return fpn_bootstrap_elf_relocations(&work);
}

void fpn_runtime_close(FpnRuntimeObject *runtime)
{
    free(runtime->sections);
    free(runtime->symbols);
}
