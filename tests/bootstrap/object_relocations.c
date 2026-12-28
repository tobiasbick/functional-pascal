/* [Documentation](../../docs/pascal/program-structure/build/bootstrap-source.md#stage-1-link-steps) */

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(FPN_TARGET_FORMAT_PE)

#include "codegen/pe/coff.h"
#include "codegen/pe/imports.h"
#include "codegen/pe/work.h"

static void put_u16(uint8_t *dst, uint16_t value)
{
    memcpy(dst, &value, sizeof(value));
}

static void put_u32(uint8_t *dst, uint32_t value)
{
    memcpy(dst, &value, sizeof(value));
}

static void put_u64(uint8_t *dst, uint64_t value)
{
    memcpy(dst, &value, sizeof(value));
}

static void put_i32(uint8_t *dst, int32_t value)
{
    memcpy(dst, &value, sizeof(value));
}

static uint32_t get_u32(const uint8_t *src)
{
    uint32_t value;
    memcpy(&value, src, sizeof(value));
    return value;
}

static uint64_t get_u64(const uint8_t *src)
{
    uint64_t value;
    memcpy(&value, src, sizeof(value));
    return value;
}

static int32_t get_i32(const uint8_t *src)
{
    int32_t value;
    memcpy(&value, src, sizeof(value));
    return value;
}

static void write_archive_header(uint8_t *out, const char *name, const char *size_field)
{
    memset(out, ' ', 60);
    memcpy(out, name, strlen(name));
    memcpy(out + 48, size_field, strlen(size_field));
    out[58] = '`';
    out[59] = '\n';
}

static bool wrap_archive(uint8_t *archive, size_t capacity, const uint8_t *member,
                         size_t member_size, size_t *out_len)
{
    char size_text[12];
    size_t padded = member_size + (member_size & 1u);
    if (8u + 60u + padded > capacity)
        return false;
    int printed = snprintf(size_text, sizeof(size_text), "%zu", member_size);
    if (printed <= 0 || (size_t)printed > 10u)
        return false;
    memcpy(archive, "!<arch>\n", 8);
    write_archive_header(archive + 8, "m0.obj/", size_text);
    memcpy(archive + 68, member, member_size);
    if (member_size & 1u)
        archive[68 + member_size] = '\n';
    *out_len = 68 + padded;
    return true;
}

/* Build a minimal 1-section, 1-symbol x86-64 COFF object (83 bytes = odd when
 * reloc_count == 0 and string_size == 4). */
static size_t build_coff_object(uint8_t *buf, uint32_t sec_flags, uint16_t reloc_count,
                                uint32_t ovfl_count, bool use_long_name,
                                uint32_t str_offset, const uint8_t *str_tail,
                                uint32_t str_tail_len)
{
    memset(buf, 0, 256);
    uint32_t raw_off = COFF_HEADER + COFF_SECTION; /* 60 */
    uint32_t raw_size = 1;
    buf[raw_off] = 0xc3; /* ret */

    uint32_t reloc_off = raw_off + raw_size; /* 61 */
    uint32_t actual_reloc_bytes = ((sec_flags & UINT32_C(0x01000000)) != 0) ? COFF_RELOCATION : 0u;
    if (actual_reloc_bytes != 0) {
        put_u32(buf + reloc_off, ovfl_count);
    }

    uint32_t sym_off = reloc_off + actual_reloc_bytes;
    uint8_t *sym = buf + sym_off;
    if (use_long_name) {
        put_u32(sym, 0);
        put_u32(sym + 4, str_offset);
    } else {
        memcpy(sym, "foo", 3);
    }
    put_u32(sym + 8, 0);  /* value */
    put_u16(sym + 12, 1); /* section 1 */
    sym[16] = 2;          /* IMAGE_SYM_CLASS_EXTERNAL */

    uint32_t str_off = sym_off + COFF_SYMBOL;
    uint32_t str_size = 4u + str_tail_len;
    put_u32(buf + str_off, str_size);
    if (str_tail_len != 0 && str_tail != NULL)
        memcpy(buf + str_off + 4, str_tail, str_tail_len);

    /* COFF header */
    put_u16(buf + 0, FPN_PE_MACHINE);
    put_u16(buf + 2, 1);
    put_u32(buf + 8, sym_off);
    put_u32(buf + 12, 1);
    put_u16(buf + 16, 0);

    /* Section header */
    uint8_t *sec = buf + COFF_HEADER;
    memcpy(sec, ".text", 5);
    put_u32(sec + 16, raw_size);
    put_u32(sec + 20, raw_off);
    put_u32(sec + 24, actual_reloc_bytes != 0 ? reloc_off : 0);
    put_u16(sec + 32, reloc_count);
    put_u32(sec + 36, sec_flags);

    return (size_t)str_off + str_size;
}

static bool test_coff_archive(void)
{
    FpnCoff archive = {0};

    /* Bad magic */
    const uint8_t bad_magic[] = "notarch\n";
    if (fpn_coff_archive(&archive, (FpnObjectBytes){bad_magic, sizeof(bad_magic) - 1})) {
        fprintf(stderr, "Expected bad archive magic rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    /* Truncated 60-byte header */
    uint8_t truncated[8 + 59];
    memset(truncated, ' ', sizeof(truncated));
    memcpy(truncated, "!<arch>\n", 8);
    archive = (FpnCoff){0};
    if (fpn_coff_archive(&archive, (FpnObjectBytes){truncated, sizeof(truncated)})) {
        fprintf(stderr, "Expected truncated header rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    /* Member size overflow > FPN_LIMIT */
    uint8_t overflow_hdr[68];
    memcpy(overflow_hdr, "!<arch>\n", 8);
    write_archive_header(overflow_hdr + 8, "big.obj/", "9999999999");
    archive = (FpnCoff){0};
    if (fpn_coff_archive(&archive, (FpnObjectBytes){overflow_hdr, sizeof(overflow_hdr)})) {
        fprintf(stderr, "Expected member size overflow rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    /* Just above FPN_LIMIT */
    write_archive_header(overflow_hdr + 8, "big.obj/", "16777217");
    archive = (FpnCoff){0};
    if (fpn_coff_archive(&archive, (FpnObjectBytes){overflow_hdr, sizeof(overflow_hdr)})) {
        fprintf(stderr, "Expected FPN_LIMIT+1 member size rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    uint8_t obj[256];
    uint8_t arch_buf[512];
    size_t arch_len = 0;

    /* Valid odd-sized member (83 bytes) with '\n' pad */
    size_t obj_len = build_coff_object(obj, UINT32_C(0x60000020), 0, 0, false, 0, NULL, 0);
    if ((obj_len & 1u) == 0 || !wrap_archive(arch_buf, sizeof(arch_buf), obj, obj_len, &arch_len)) {
        fprintf(stderr, "Failed to build odd-sized COFF archive\n");
        return false;
    }
    archive = (FpnCoff){0};
    if (!fpn_coff_archive(&archive, (FpnObjectBytes){arch_buf, arch_len}) || archive.count != 1) {
        fprintf(stderr, "Expected valid odd-sized COFF member to be accepted\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    /* Writable + executable section (0xE0000000) */
    obj_len = build_coff_object(obj, UINT32_C(0xE0000000), 0, 0, false, 0, NULL, 0);
    if (!wrap_archive(arch_buf, sizeof(arch_buf), obj, obj_len, &arch_len))
        return false;
    archive = (FpnCoff){0};
    if (fpn_coff_archive(&archive, (FpnObjectBytes){arch_buf, arch_len})) {
        fprintf(stderr, "Expected W+X COFF section rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    /* IMAGE_SCN_LNK_NRELOC_OVFL with extended count < UINT16_MAX */
    obj_len = build_coff_object(obj, UINT32_C(0x61000020), UINT16_MAX, 10u, false, 0, NULL, 0);
    if (!wrap_archive(arch_buf, sizeof(arch_buf), obj, obj_len, &arch_len))
        return false;
    archive = (FpnCoff){0};
    if (fpn_coff_archive(&archive, (FpnObjectBytes){arch_buf, arch_len})) {
        fprintf(stderr, "Expected NRELOC_OVFL count < UINT16_MAX rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    /* String table offset < 4 */
    const uint8_t ok_name[] = "longsym\0";
    obj_len = build_coff_object(obj, UINT32_C(0x60000020), 0, 0, true, 3u, ok_name, (uint32_t)sizeof(ok_name));
    if (!wrap_archive(arch_buf, sizeof(arch_buf), obj, obj_len, &arch_len))
        return false;
    archive = (FpnCoff){0};
    if (fpn_coff_archive(&archive, (FpnObjectBytes){arch_buf, arch_len})) {
        fprintf(stderr, "Expected string-table offset < 4 rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    /* Unterminated string table entry */
    const uint8_t bad_name[] = {'u', 'n', 't', 'e', 'r', 'm'};
    obj_len = build_coff_object(obj, UINT32_C(0x60000020), 0, 0, true, 4u, bad_name, (uint32_t)sizeof(bad_name));
    if (!wrap_archive(arch_buf, sizeof(arch_buf), obj, obj_len, &arch_len))
        return false;
    archive = (FpnCoff){0};
    if (fpn_coff_archive(&archive, (FpnObjectBytes){arch_buf, arch_len})) {
        fprintf(stderr, "Expected unterminated string-table rejection\n");
        fpn_coff_close(&archive);
        return false;
    }
    fpn_coff_close(&archive);

    return true;
}

static bool test_coff_import(void)
{
    static const uint8_t map[] = "malloc ucrtbase.dll\r\n";
    FpnCode code = {0};
    code.map = (FpnObjectBytes){map, sizeof(map) - 1};

    size_t idx_direct = 99, idx_indirect = 99, idx_missing = 99;
    bool indirect = true;
    if (!fpn_coff_import(&code, "malloc", &idx_direct, &indirect) || indirect || idx_direct != 0) {
        fprintf(stderr, "Expected direct malloc import from CRLF map\n");
        free(code.platform_symbols);
        return false;
    }
    if (!fpn_coff_import(&code, "__imp_malloc", &idx_indirect, &indirect) || !indirect ||
        idx_indirect != idx_direct || code.platform_symbol_count != 1) {
        fprintf(stderr, "Expected __imp_malloc to strip prefix and set indirect\n");
        free(code.platform_symbols);
        return false;
    }
    if (code.platform_symbols[0].file.length != 12 ||
        memcmp(code.platform_symbols[0].file.bytes, "ucrtbase.dll", 12) != 0 ||
        code.platform_symbols[0].symbol.length != 6 ||
        memcmp(code.platform_symbols[0].symbol.bytes, "malloc", 6) != 0) {
        fprintf(stderr, "Unexpected parsed CRLF import symbol or library\n");
        free(code.platform_symbols);
        return false;
    }
    if (fpn_coff_import(&code, "unknown_symbol", &idx_missing, &indirect)) {
        fprintf(stderr, "Expected unknown COFF import rejection\n");
        free(code.platform_symbols);
        return false;
    }
    free(code.platform_symbols);
    return true;
}

static void make_reloc(uint8_t record[COFF_RELOCATION], uint32_t offset,
                       uint32_t sym_index, uint16_t type)
{
    put_u32(record, offset);
    put_u32(record + 4, sym_index);
    put_u16(record + 8, type);
}

static bool test_coff_relocations(void)
{
    /* COFF_ADDR64 adds FPN_PE_BASE + destination and appends RVA to bases. */
    uint8_t text_bytes[64];
    memset(text_bytes, 0, sizeof(text_bytes));
    put_u64(text_bytes + 8, 16u);

    uint8_t relocs[10];
    make_reloc(relocs, 8u, 1u, 1u); /* COFF_ADDR64 */

    FpnCoffSection sections[2] = {
        {.size = 64, .relocations = 0, .count = 1, .alignment = 1,
         .rva = FPN_PE_TEXT_RVA, .output = 0, .group = COFF_TEXT},
        {.size = 64, .alignment = 1, .rva = FPN_PE_TEXT_RVA + 0x1000u,
         .output = 0, .group = COFF_DATA}
    };
    FpnCoffSymbol symbols[2] = {
        {.name = "src", .section = 1, .storage = 2},
        {.name = "dst", .value = 0x20u, .section = 2, .storage = 2}
    };
    FpnCoffObject object = {
        .input = {relocs, sizeof(relocs)},
        .sections = sections, .symbols = symbols,
        .section_count = 2, .symbol_count = 2
    };
    FpnCoff link = {.objects = &object, .count = 1};
    FpnBuffer text_buf = {.data = text_bytes, .length = sizeof(text_bytes), .capacity = sizeof(text_bytes)};
    FpnBuffer bases = {0};
    FpnBuffer *groups[COFF_UNWIND + 1] = {NULL, &text_buf, NULL, NULL, NULL};
    FpnCode code = {0};
    FpnCoffRelocateWork work = {
        .link = &link, .groups = groups, .bases = &bases, .bootstrap = &code
    };

    if (!fpn_bootstrap_coff_relocations(&work)) {
        fprintf(stderr, "COFF_ADDR64 relocation failed\n");
        free(bases.data);
        return false;
    }
    uint64_t expected_addr = FPN_PE_BASE + (FPN_PE_TEXT_RVA + 0x1020u) + 16u;
    if (get_u64(text_bytes + 8) != expected_addr || bases.length != 4 ||
        get_u32(bases.data) != FPN_PE_TEXT_RVA + 8u) {
        fprintf(stderr, "Unexpected COFF_ADDR64 result or bases entry\n");
        free(bases.data);
        return false;
    }

    /* COFF_RVA32 valid and overflow (> UINT32_MAX) */
    make_reloc(relocs, 16u, 1u, 3u); /* COFF_RVA32 */
    put_u32(text_bytes + 16, 4u);
    bases.length = 0;
    if (!fpn_bootstrap_coff_relocations(&work) ||
        get_u32(text_bytes + 16) != FPN_PE_TEXT_RVA + 0x1024u) {
        fprintf(stderr, "Unexpected valid COFF_RVA32 result\n");
        free(bases.data);
        return false;
    }
    put_u32(text_bytes + 16, UINT32_MAX);
    if (fpn_bootstrap_coff_relocations(&work)) {
        fprintf(stderr, "Expected COFF_RVA32 overflow rejection\n");
        free(bases.data);
        return false;
    }

    /* COFF_REL32 (4) and COFF_REL32_5 (9) displacement arithmetic */
    make_reloc(relocs, 20u, 1u, 4u);
    put_i32(text_bytes + 20, 5);
    if (!fpn_bootstrap_coff_relocations(&work)) {
        fprintf(stderr, "COFF_REL32 failed\n");
        free(bases.data);
        return false;
    }
    int32_t expected_rel32 = (int32_t)((int64_t)(FPN_PE_TEXT_RVA + 0x1020u) + 5 -
                                       (int64_t)(FPN_PE_TEXT_RVA + 20u) - 4);
    if (get_i32(text_bytes + 20) != expected_rel32) {
        fprintf(stderr, "Unexpected COFF_REL32 displacement\n");
        free(bases.data);
        return false;
    }

    make_reloc(relocs, 24u, 1u, 9u); /* COFF_REL32_5 */
    put_i32(text_bytes + 24, -3);
    if (!fpn_bootstrap_coff_relocations(&work)) {
        fprintf(stderr, "COFF_REL32_5 failed\n");
        free(bases.data);
        return false;
    }
    int32_t expected_rel32_5 = (int32_t)((int64_t)(FPN_PE_TEXT_RVA + 0x1020u) - 3 -
                                         (int64_t)(FPN_PE_TEXT_RVA + 24u) - 9);
    if (get_i32(text_bytes + 24) != expected_rel32_5) {
        fprintf(stderr, "Unexpected COFF_REL32_5 displacement\n");
        free(bases.data);
        return false;
    }

    /* Jump stub validation */
    sections[0].count = 0;
    uint8_t stub_file[16];
    memset(stub_file, 0, sizeof(stub_file));
    stub_file[0] = 0xff;
    stub_file[1] = 0x25;
    FpnPlatformSymbol platform_sym = {.slot = FPN_PE_TEXT_RVA + 64u};
    code.platform_symbols = &platform_sym;
    code.platform_symbol_count = 1;
    code.file = (FpnBuffer){.data = stub_file, .length = sizeof(stub_file), .capacity = sizeof(stub_file)};
    symbols[0].import_index = 0;

    /* Valid jump stub */
    symbols[0].jump = FPN_PE_TEXT_RVA;
    if (!fpn_bootstrap_coff_relocations(&work) || get_i32(stub_file + 2) != 58) {
        fprintf(stderr, "Expected valid jump stub patch\n");
        free(bases.data);
        return false;
    }

    /* jump < FPN_PE_TEXT_RVA */
    symbols[0].jump = FPN_PE_TEXT_RVA - 1u;
    if (fpn_bootstrap_coff_relocations(&work)) {
        fprintf(stderr, "Expected rejection for jump < FPN_PE_TEXT_RVA\n");
        free(bases.data);
        return false;
    }

    /* jump past file.length - 6 */
    symbols[0].jump = FPN_PE_TEXT_RVA + 11u;
    if (fpn_bootstrap_coff_relocations(&work)) {
        fprintf(stderr, "Expected rejection for jump past file.length - 6\n");
        free(bases.data);
        return false;
    }

    /* delta64 outside INT32_MIN..INT32_MAX */
    symbols[0].jump = FPN_PE_TEXT_RVA;
    platform_sym.slot = (size_t)INT32_MAX + FPN_PE_TEXT_RVA + 100u;
    if (fpn_bootstrap_coff_relocations(&work)) {
        fprintf(stderr, "Expected rejection for jump delta64 overflow\n");
        free(bases.data);
        return false;
    }

    /* Weak external fallback vs strong override */
    FpnCoffSymbol strong_sym = {.name = "wk", .section = 1, .storage = 2};
    FpnCoffDefinition strong_def = {.symbol = &strong_sym, .object = &object};
    FpnCoffSymbol weak_syms[2] = {
        {.name = "wk", .weak = 1u, .section = 0, .storage = 105, .definition = NULL},
        {.name = "fallback", .section = 1, .storage = 2}
    };
    FpnCoffObject weak_obj = {.symbols = weak_syms, .symbol_count = 2};
    uint8_t weak_reloc[COFF_RELOCATION];
    make_reloc(weak_reloc, 0, 0, 4u);

    if (fpn_coff_relocation_symbol(&weak_obj, weak_reloc) != &weak_syms[1]) {
        fprintf(stderr, "Expected weak external to fall back to auxiliary symbol\n");
        free(bases.data);
        return false;
    }
    weak_syms[0].definition = &strong_def;
    if (fpn_coff_relocation_symbol(&weak_obj, weak_reloc) != &weak_syms[0]) {
        fprintf(stderr, "Expected strong definition to override weak external\n");
        free(bases.data);
        return false;
    }

    free(bases.data);
    return true;
}

static bool test_pe_imports(void)
{
    /* Valid single import */
    FpnPlatformSymbol valid = {
        .file = {.bytes = "ucrtbase.dll", .length = 12},
        .symbol = {.bytes = "malloc", .length = 6}
    };
    FpnCode code = {.platform_symbols = &valid, .platform_symbol_count = 1};
    FpnBuffer out = {0};
    uint32_t dir_size = 0;
    if (!fpn_pe_imports(&code, 0x2000u, &out, &dir_size) ||
        dir_size != 2 * FPN_PE_DESCRIPTOR_BYTES || valid.slot == 0) {
        fprintf(stderr, "Expected valid fpn_pe_imports result\n");
        free(out.data);
        return false;
    }
    free(out.data);

    /* Size addition overflow in file.length */
    FpnPlatformSymbol overflow_file = {
        .file = {.bytes = "a.dll", .length = SIZE_MAX},
        .symbol = {.bytes = "fn", .length = 2}
    };
    code = (FpnCode){.platform_symbols = &overflow_file, .platform_symbol_count = 1};
    out = (FpnBuffer){0};
    dir_size = 0;
    if (fpn_pe_imports(&code, 0x2000u, &out, &dir_size)) {
        fprintf(stderr, "Expected fpn_pe_imports file length overflow rejection\n");
        free(out.data);
        return false;
    }
    free(out.data);

    /* Combined file.length + symbol.length overflow past FPN_LIMIT */
    static const char big_sym[200] = "fn";
    FpnPlatformSymbol overflow_sum = {
        .file = {.bytes = "a.dll", .length = FPN_LIMIT - 100u},
        .symbol = {.bytes = big_sym, .length = sizeof(big_sym)}
    };
    code = (FpnCode){.platform_symbols = &overflow_sum, .platform_symbol_count = 1};
    out = (FpnBuffer){0};
    dir_size = 0;
    if (fpn_pe_imports(&code, 0x2000u, &out, &dir_size)) {
        fprintf(stderr, "Expected fpn_pe_imports combined length overflow rejection\n");
        free(out.data);
        return false;
    }
    free(out.data);

    /* A first symbol at the exact limit must not hide a second one. */
    FpnPlatformSymbol exact[2] = {valid, valid};
    exact[0].symbol.length = FPN_LIMIT - FPN_PE_DESCRIPTOR_BYTES
        - FPN_PE_IMPORT_OVERHEAD - exact[0].file.length;
    exact[0].symbol.bytes = NULL;
    code = (FpnCode){.platform_symbols = exact, .platform_symbol_count = 2};
    out = (FpnBuffer){0};
    if (fpn_pe_imports(&code, 0x2000u, &out, &dir_size) || out.data != NULL) {
        fprintf(stderr, "Expected rejection before allocating an oversized import table\n");
        free(out.data);
        return false;
    }

    return true;
}

int main(void)
{
    return test_coff_archive() && test_coff_import() &&
           test_coff_relocations() && test_pe_imports() ? EXIT_SUCCESS : EXIT_FAILURE;
}

#elif defined(FPN_TARGET_FORMAT_ELF)

#include "codegen/elf/runtime_object.h"

static size_t append_bytes(uint8_t *buf, size_t *pos, const void *src, size_t len)
{
    size_t start = *pos;
    if (src != NULL)
        memcpy(buf + start, src, len);
    else
        memset(buf + start, 0, len);
    *pos += len;
    return start;
}

/* Build a minimal ELF64 relocatable object with sections:
 * 0: NULL, 1: .text (or .data), 2: .strtab, 3: .symtab, 4: .rela.target */
static size_t build_elf_object(uint8_t *buf, bool writable_target,
                               const char *target_sym, uint32_t reloc_type)
{
    memset(buf, 0, 2048);
    size_t pos = sizeof(Elf64_Ehdr);

    /* Section 1 payload */
    size_t target_off = append_bytes(buf, &pos, NULL, 16);

    /* Section 2: string table */
    char strtab[256];
    memset(strtab, 0, sizeof(strtab));
    size_t s = 1;
    uint32_t off_z = (uint32_t)s;
    memcpy(strtab + s, "z_def", 6);
    s += 6;
    uint32_t off_a = (uint32_t)s;
    memcpy(strtab + s, "a_def", 6);
    s += 6;
    uint32_t off_m = (uint32_t)s;
    memcpy(strtab + s, "m_def", 6);
    s += 6;
    uint32_t off_t = (uint32_t)s;
    size_t tlen = strlen(target_sym) + 1;
    memcpy(strtab + s, target_sym, tlen);
    s += tlen;
    size_t str_off = append_bytes(buf, &pos, strtab, s);

    /* Section 3: symbol table (unsorted globals z_def, a_def, m_def + target undef) */
    Elf64_Sym syms[5];
    memset(syms, 0, sizeof(syms));
    syms[1] = (Elf64_Sym){.st_name = off_z, .st_info = ELF64_ST_INFO(STB_GLOBAL, STT_FUNC), .st_shndx = 1};
    syms[2] = (Elf64_Sym){.st_name = off_a, .st_info = ELF64_ST_INFO(STB_GLOBAL, STT_FUNC), .st_shndx = 1};
    syms[3] = (Elf64_Sym){.st_name = off_m, .st_info = ELF64_ST_INFO(STB_GLOBAL, STT_FUNC), .st_shndx = 1};
    syms[4] = (Elf64_Sym){.st_name = off_t, .st_info = ELF64_ST_INFO(STB_GLOBAL, STT_NOTYPE), .st_shndx = SHN_UNDEF};
    size_t sym_off = append_bytes(buf, &pos, syms, sizeof(syms));

    /* Section 4: relocation table referencing symbol 4 */
    Elf64_Rela rela = {.r_offset = 0, .r_info = ELF64_R_INFO(4, reloc_type), .r_addend = 0};
    size_t rela_off = append_bytes(buf, &pos, &rela, sizeof(rela));

    /* Section headers */
    Elf64_Shdr shdrs[5];
    memset(shdrs, 0, sizeof(shdrs));
    shdrs[1] = (Elf64_Shdr){
        .sh_type = SHT_PROGBITS,
        .sh_flags = SHF_ALLOC | (writable_target ? SHF_WRITE : SHF_EXECINSTR),
        .sh_offset = target_off, .sh_size = 16, .sh_addralign = 8
    };
    shdrs[2] = (Elf64_Shdr){
        .sh_type = SHT_STRTAB, .sh_offset = str_off, .sh_size = s, .sh_addralign = 1
    };
    shdrs[3] = (Elf64_Shdr){
        .sh_type = SHT_SYMTAB, .sh_offset = sym_off, .sh_size = sizeof(syms),
        .sh_link = 2, .sh_info = 1, .sh_addralign = 8, .sh_entsize = sizeof(Elf64_Sym)
    };
    shdrs[4] = (Elf64_Shdr){
        .sh_type = SHT_RELA, .sh_offset = rela_off, .sh_size = sizeof(rela),
        .sh_link = 3, .sh_info = 1, .sh_addralign = 8, .sh_entsize = sizeof(Elf64_Rela)
    };
    size_t sh_off = append_bytes(buf, &pos, shdrs, sizeof(shdrs));

    Elf64_Ehdr ehdr;
    memset(&ehdr, 0, sizeof(ehdr));
    static const unsigned char ident[] = {ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3,
                                          ELFCLASS64, ELFDATA2LSB, EV_CURRENT};
    memcpy(ehdr.e_ident, ident, sizeof(ident));
    ehdr.e_type = ET_REL;
    ehdr.e_machine = FPN_ELF_MACHINE;
    ehdr.e_version = EV_CURRENT;
    ehdr.e_shoff = sh_off;
    ehdr.e_shentsize = sizeof(Elf64_Shdr);
    ehdr.e_shnum = 5;
    memcpy(buf, &ehdr, sizeof(ehdr));
    return pos;
}

static bool test_elf_open(void)
{
    uint8_t obj[2048];
    FpnRuntimeObject runtime = {0};
    FpnCode code = {0};

    /* Sorted definition lookup resolves "m_def" from unsorted global symbols. */
    size_t len = build_elf_object(obj, false, "m_def", R_X86_64_PLT32);
    code.runtime = (FpnObjectBytes){obj, len};
    if (!fpn_runtime_open(&runtime, &code) || runtime.symbols[4].definition != 3 ||
        runtime.external_count != 0) {
        fprintf(stderr, "Expected sorted definition lookup to resolve m_def\n");
        fpn_runtime_close(&runtime);
        return false;
    }
    fpn_runtime_close(&runtime);

    /* Reject unresolved fpn_* symbol */
    runtime = (FpnRuntimeObject){0};
    len = build_elf_object(obj, false, "fpn_missing", R_X86_64_PLT32);
    code.runtime = (FpnObjectBytes){obj, len};
    if (fpn_runtime_open(&runtime, &code)) {
        fprintf(stderr, "Expected unresolved fpn_* rejection\n");
        fpn_runtime_close(&runtime);
        return false;
    }
    fpn_runtime_close(&runtime);

    /* Reject unresolved fpas_* symbol */
    runtime = (FpnRuntimeObject){0};
    len = build_elf_object(obj, false, "fpas_missing", R_X86_64_PLT32);
    code.runtime = (FpnObjectBytes){obj, len};
    if (fpn_runtime_open(&runtime, &code)) {
        fprintf(stderr, "Expected unresolved fpas_* rejection\n");
        fpn_runtime_close(&runtime);
        return false;
    }
    fpn_runtime_close(&runtime);

    /* Reject R_X86_64_64 external relocation in non-writable section */
    runtime = (FpnRuntimeObject){0};
    len = build_elf_object(obj, false, "malloc", R_X86_64_64);
    code.runtime = (FpnObjectBytes){obj, len};
    if (fpn_runtime_open(&runtime, &code)) {
        fprintf(stderr, "Expected R_X86_64_64 external reloc rejection in read-only section\n");
        fpn_runtime_close(&runtime);
        return false;
    }
    fpn_runtime_close(&runtime);

    /* Accept R_X86_64_64 external relocation in writable section */
    runtime = (FpnRuntimeObject){0};
    len = build_elf_object(obj, true, "malloc", R_X86_64_64);
    code.runtime = (FpnObjectBytes){obj, len};
    if (!fpn_runtime_open(&runtime, &code) || runtime.external_count != 1 ||
        runtime.absolute_count != 1) {
        fprintf(stderr, "Expected R_X86_64_64 external reloc acceptance in writable section\n");
        fpn_runtime_close(&runtime);
        return false;
    }
    fpn_runtime_close(&runtime);

    return true;
}

static bool test_elf_relocations(void)
{
    uint8_t image[128];
    memset(image, 0, sizeof(image));
    FpnRuntimeSymbol syms[2] = {
        {0},
        {.external = true, .jump = 16, .got = 64}
    };
    FpnRuntimeObject runtime = {.symbol_count = 2, .symbols = syms};
    FpnElfRelocateWork work = {.runtime = &runtime, .image = image, .extent = sizeof(image)};

    /* Valid jump stub patch: got - (jump + 6) = 42 */
    if (!fpn_bootstrap_elf_relocations(&work)) {
        fprintf(stderr, "Expected valid ELF jump stub patch\n");
        return false;
    }
    int32_t disp = 0;
    memcpy(&disp, image + 18, sizeof(disp));
    if (disp != 42) {
        fprintf(stderr, "Unexpected ELF jump stub displacement\n");
        return false;
    }

    /* Jump stub offset out of range */
    syms[1].jump = sizeof(image) - 5;
    if (fpn_bootstrap_elf_relocations(&work)) {
        fprintf(stderr, "Expected rejection for ELF jump stub past end\n");
        return false;
    }
    syms[1].jump = sizeof(image) + 1;
    if (fpn_bootstrap_elf_relocations(&work)) {
        fprintf(stderr, "Expected rejection for ELF jump stub beyond image\n");
        return false;
    }

    /* 32-bit displacement overflow on jump stub */
    syms[1].jump = 16;
    syms[1].got = (size_t)INT32_MAX + 100u;
    if (fpn_bootstrap_elf_relocations(&work)) {
        fprintf(stderr, "Expected rejection for ELF jump stub displacement overflow\n");
        return false;
    }

    /* 32-bit displacement overflow on PC32 relocation */
    Elf64_Rela rela = {.r_offset = 0, .r_info = ELF64_R_INFO(1, R_X86_64_PC32), .r_addend = 0};
    FpnRuntimeSection sections[4] = {
        {0},
        {.input = {.sh_type = SHT_PROGBITS, .sh_flags = SHF_ALLOC | SHF_EXECINSTR, .sh_size = 16},
         .output = 8},
        {.input = {.sh_type = SHT_SYMTAB}},
        {.input = {.sh_type = SHT_RELA, .sh_info = 1, .sh_link = 2,
                   .sh_entsize = sizeof(Elf64_Rela), .sh_size = sizeof(Elf64_Rela)},
         .bytes = (const uint8_t *)&rela, .symbol_base = 0}
    };
    syms[1] = (FpnRuntimeSymbol){
        .input = {.st_shndx = 1, .st_value = (Elf64_Addr)((uint64_t)INT32_MAX + 100u)},
        .external = false
    };
    sections[1].input.sh_size = (Elf64_Xword)((uint64_t)INT32_MAX + 100u);
    runtime = (FpnRuntimeObject){
        .section_count = 4, .symbol_count = 2, .sections = sections, .symbols = syms
    };
    if (fpn_bootstrap_elf_relocations(&work)) {
        fprintf(stderr, "Expected rejection for ELF PC32 displacement overflow\n");
        return false;
    }

    return true;
}

int main(void)
{
    return test_elf_open() && test_elf_relocations() ? EXIT_SUCCESS : EXIT_FAILURE;
}

#else

int main(void)
{
    return EXIT_SUCCESS;
}

#endif
