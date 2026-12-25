/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/elf/runtime_object.h"

#include <stdlib.h>
#include <string.h>

static uint32_t elf_hash(const char *name)
{
    uint32_t hash = 0;
    while (*name != '\0') {
        hash = (hash << 4) + (uint8_t)*name++;
        uint32_t high = hash & UINT32_C(0xf0000000);
        hash ^= (high >> 24) | high;
    }
    return hash;
}

/* Translate external pointer initializers in writable data to loader relocations. */
static bool append_absolute_relocations(const FpnRuntimeObject *runtime, Elf64_Rela *relocations)
{
    size_t count = 0;
    for (size_t i = 0; i < runtime->section_count; ++i) {
        const Elf64_Shdr *section = &runtime->sections[i].input;
        if (section->sh_type != SHT_RELA) {
            continue;
        }
        const FpnRuntimeSection *target = &runtime->sections[section->sh_info];
        if (target->output == 0 || (target->input.sh_flags & SHF_WRITE) == 0) {
            continue;
        }
        for (size_t offset = 0; offset < section->sh_size; offset += sizeof(Elf64_Rela)) {
            Elf64_Rela rela;
            const FpnRuntimeSection *entry = &runtime->sections[i];
            memcpy(&rela, entry->bytes + section->sh_offset + offset, sizeof(rela));
            const FpnRuntimeSymbol *symbol = &runtime->symbols[entry->symbol_base + ELF64_R_SYM(rela.r_info)];
            if (ELF64_R_TYPE(rela.r_info) == FPN_ELF_RELOC_ABSOLUTE && symbol->external) {
                if (count >= runtime->absolute_count || symbol->dynamic_index == 0) {
                    return false;
                }
                relocations[count++] = (Elf64_Rela){
                    .r_offset = FPN_BASE + target->output + rela.r_offset,
                    .r_info = ELF64_R_INFO(symbol->dynamic_index, FPN_ELF_RELOC_ABSOLUTE),
                    .r_addend = rela.r_addend
                };
            }
        }
    }
    return count == runtime->absolute_count;
}

static void add_dynamic_symbol(FpnBuffer *file, size_t string_start, Elf64_Sym *symbol, const char *name,
                               size_t length)
{
    symbol->st_name = (uint32_t)(file->length - string_start);
    symbol->st_info = ELF64_ST_INFO(STB_GLOBAL, STT_NOTYPE);
    fpn_append(file, name, length);
    fpn_append(file, "", 1);
}

static bool file_name(FpasString file, const char *name)
{
    size_t length = strlen(name);
    return file.bytes != NULL && file.length == length && memcmp(file.bytes, name, length) == 0;
}

static bool needs_library(const FpnCode *code, const char *name)
{
    for (size_t index = 0; index < code->platform_symbol_count; ++index)
        if (file_name(code->platform_symbols[index].file, name))
            return true;
    return false;
}

static Elf64_Half symbol_version(const char *name, size_t length)
{
    /* The GLIBC_2.2.5 compatibility realpath rejects a NULL output buffer. */
    if (length == sizeof("realpath") - 1 && memcmp(name, "realpath", length) == 0) {
        return 2;
    }
    /* The GLIBC_2.2.5 compatibility pthread_cond_* shims do not support NPTL condattr clocks. */
    if ((length == sizeof("pthread_cond_init") - 1 && memcmp(name, "pthread_cond_init", length) == 0) ||
        (length == sizeof("pthread_cond_destroy") - 1 && memcmp(name, "pthread_cond_destroy", length) == 0) ||
        (length == sizeof("pthread_cond_wait") - 1 && memcmp(name, "pthread_cond_wait", length) == 0) ||
        (length == sizeof("pthread_cond_timedwait") - 1 && memcmp(name, "pthread_cond_timedwait", length) == 0) ||
        (length == sizeof("pthread_cond_signal") - 1 && memcmp(name, "pthread_cond_signal", length) == 0) ||
        (length == sizeof("pthread_cond_broadcast") - 1 && memcmp(name, "pthread_cond_broadcast", length) == 0)) {
        return 3;
    }
    return VER_NDX_GLOBAL;
}

static bool emit_link_tables(FpnRuntimeObject *runtime, FpnCode *code, Elf64_Dyn *dynamic,
                             Elf64_Sym *symbols, Elf64_Rela *relocations, Elf64_Half *versions, size_t extra)
{
    FpnBuffer *file = &code->file;
    enum {
        LIBC_NAME = 1,
        LIBM_NAME = sizeof("\0" FPN_ELF_LIBC),
        RUNPATH = sizeof("\0" FPN_ELF_LIBC "\0" FPN_ELF_LIBM)
    };
    static const char strings[] = "\0" FPN_ELF_LIBC "\0" FPN_ELF_LIBM "\0$ORIGIN";
    static const char version[] = "GLIBC_2.3";
    static const char cond_version[] = "GLIBC_2.3.2";
    size_t string_start = fpn_append(file, strings, sizeof(strings));
    size_t version_name = fpn_append(file, version, sizeof(version)) - string_start;
    size_t cond_version_name = fpn_append(file, cond_version, sizeof(cond_version)) - string_start;
    const bool runtime_tls = fpn_runtime_external(
        runtime, (FpasString){.bytes = "TLS_client_method", .length = sizeof("TLS_client_method") - 1}) != NULL;
    const bool need_ssl = runtime_tls || needs_library(code, FPN_ELF_LIBSSL);
    const bool need_crypto = runtime_tls || needs_library(code, FPN_ELF_LIBCRYPTO);
    size_t ssl_name = 0, crypto_name = 0;
    if (need_ssl)
        ssl_name = fpn_append(file, FPN_ELF_LIBSSL, sizeof(FPN_ELF_LIBSSL)) - string_start;
    if (need_crypto)
        crypto_name = fpn_append(file, FPN_ELF_LIBCRYPTO, sizeof(FPN_ELF_LIBCRYPTO)) - string_start;
    size_t next = 1;
    for (size_t i = 1; i < runtime->symbol_count; ++i) {
        FpnRuntimeSymbol *symbol = &runtime->symbols[i];
        if (!symbol->external) {
            continue;
        }
        symbol->dynamic_index = next;
        size_t name_length = strlen(symbol->name);
        add_dynamic_symbol(file, string_start, &symbols[next], symbol->name, name_length);
        versions[next] = symbol_version(symbol->name, name_length);
        relocations[next - 1] = (Elf64_Rela){.r_offset = FPN_BASE + symbol->got,
            .r_info = ELF64_R_INFO(next, FPN_ELF_RELOC_GLOBAL)};
        ++next;
    }
    for (size_t i = 0; i < code->platform_symbol_count; ++i) {
        const FpnPlatformSymbol *symbol = &code->platform_symbols[i];
        if (fpn_runtime_external(runtime, symbol->symbol) != NULL) {
            continue;
        }
        add_dynamic_symbol(file, string_start, &symbols[next], symbol->symbol.bytes, symbol->symbol.length);
        versions[next] = symbol_version(symbol->symbol.bytes, symbol->symbol.length);
        relocations[next - 1] = (Elf64_Rela){.r_offset = FPN_BASE + symbol->slot,
            .r_info = ELF64_R_INFO(next, FPN_ELF_RELOC_GLOBAL)};
        ++next;
    }
    size_t bound = runtime->external_count + extra;
    if (next - 1 != bound || !append_absolute_relocations(runtime, relocations + bound)) {
        return false;
    }
    size_t string_size = file->length - string_start;
    fpn_align(file, 8);
    size_t symbol_start = fpn_append(file, symbols, next * sizeof(*symbols));
    uint32_t hash[] = {1, (uint32_t)next, 0};
    size_t hash_start = fpn_append(file, hash, sizeof(hash));
    fpn_append(file, NULL, next * sizeof(uint32_t));
    fpn_align(file, 8);
    size_t rela_size = (bound + runtime->absolute_count) * sizeof(*relocations);
    size_t rela_start = fpn_append(file, relocations, rela_size);
    size_t version_start = fpn_append(file, versions, next * sizeof(*versions));
    fpn_align(file, 4);
    const Elf64_Verneed library = {.vn_version = VER_NEED_CURRENT, .vn_cnt = 2, .vn_file = LIBC_NAME,
                                   .vn_aux = sizeof(library)};
    const Elf64_Vernaux auxiliaries[2] = {
        {.vna_hash = elf_hash(version), .vna_other = 2, .vna_name = (uint32_t)version_name,
         .vna_next = sizeof(Elf64_Vernaux)},
        {.vna_hash = elf_hash(cond_version), .vna_other = 3, .vna_name = (uint32_t)cond_version_name,
         .vna_next = 0}
    };
    size_t needed_start = fpn_append(file, &library, sizeof(library));
    fpn_append(file, auxiliaries, sizeof(auxiliaries));
    size_t entry = 0;
    memset(dynamic, 0, FPN_DYNAMIC_COUNT * sizeof(*dynamic));
    dynamic[entry++] = (Elf64_Dyn){DT_NEEDED, {.d_val = LIBC_NAME}};
    dynamic[entry++] = (Elf64_Dyn){DT_NEEDED, {.d_val = LIBM_NAME}};
    if (need_ssl)
        dynamic[entry++] = (Elf64_Dyn){DT_NEEDED, {.d_val = ssl_name}};
    if (need_crypto)
        dynamic[entry++] = (Elf64_Dyn){DT_NEEDED, {.d_val = crypto_name}};
    const Elf64_Dyn entries[] = {
        {DT_RUNPATH, {.d_val = RUNPATH}},
        {DT_HASH, {.d_ptr = FPN_BASE + hash_start}},
        {DT_STRTAB, {.d_ptr = FPN_BASE + string_start}}, {DT_STRSZ, {.d_val = string_size}},
        {DT_SYMTAB, {.d_ptr = FPN_BASE + symbol_start}}, {DT_SYMENT, {.d_val = sizeof(Elf64_Sym)}},
        {DT_RELA, {.d_ptr = FPN_BASE + rela_start}}, {DT_RELASZ, {.d_val = rela_size}},
        {DT_RELAENT, {.d_val = sizeof(Elf64_Rela)}},
        {DT_VERSYM, {.d_ptr = FPN_BASE + version_start}},
        {DT_VERNEED, {.d_ptr = FPN_BASE + needed_start}}, {DT_VERNEEDNUM, {.d_val = 1}},
        {DT_NULL, {.d_val = 0}}
    };
    if (entry + sizeof(entries) / sizeof(entries[0]) > FPN_DYNAMIC_COUNT)
        return false;
    memcpy(dynamic + entry, entries, sizeof(entries));
    return !file->failed;
}

bool fpn_bootstrap_elf_loader(FpnRuntimeObject *runtime, FpnCode *code, size_t extra, Elf64_Dyn *dynamic)
{
    size_t bound = runtime->external_count + extra;
    size_t bytes_per_symbol = sizeof(Elf64_Sym) + sizeof(uint32_t) + sizeof(Elf64_Half) + sizeof(Elf64_Rela);
    if (bound > FPN_LIMIT / bytes_per_symbol || runtime->absolute_count > FPN_LIMIT / sizeof(Elf64_Rela)) {
        return false;
    }
    Elf64_Sym *symbols = calloc(bound + 1, sizeof(*symbols));
    Elf64_Rela *relocations = calloc(bound + runtime->absolute_count, sizeof(*relocations));
    Elf64_Half *versions = calloc(bound + 1, sizeof(*versions));
    bool ok = symbols != NULL && relocations != NULL && versions != NULL &&
              emit_link_tables(runtime, code, dynamic, symbols, relocations, versions, extra);
    free(symbols);
    free(relocations);
    free(versions);
    return ok;
}
