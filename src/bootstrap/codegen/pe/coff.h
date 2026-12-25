/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_NATIVE_COFF_H
#define FPAS_NATIVE_COFF_H

#include "codegen/image.h"

enum { FPN_PE_TEXT_RVA = FPN_PAGE };
enum { COFF_HEADER = 20, COFF_SECTION = 40, COFF_SYMBOL = 18, COFF_RELOCATION = 10 };
#define FPN_PE_BASE UINT64_C(0x140000000)

typedef enum { COFF_IGNORE, COFF_TEXT, COFF_READONLY, COFF_DATA, COFF_UNWIND } FpnCoffGroup;

typedef struct {
    uint32_t size, body, relocations, count, alignment, rva;
    size_t output;
    FpnCoffGroup group;
} FpnCoffSection;

typedef struct FpnCoffSymbol {
    const char *name;
    char short_name[9];
    uint32_t value, weak;
    int16_t section;
    uint8_t storage;
    const struct FpnCoffDefinition *definition;
    size_t import_index;
    uint32_t jump, common_rva;
    bool imported, indirect;
} FpnCoffSymbol;

typedef struct {
    FpnObjectBytes input;
    FpnCoffSection *sections;
    FpnCoffSymbol *symbols;
    size_t section_count, symbol_count;
} FpnCoffObject;

typedef struct FpnCoffDefinition {
    FpnCoffSymbol *symbol;
    const FpnCoffObject *object;
} FpnCoffDefinition;

/* Owns parsed section and symbol tables. Member bytes are borrowed from the bundle. */
typedef struct {
    FpnCoffObject *objects;
    size_t count, capacity;
    FpnCoffDefinition *definitions;
    size_t definition_count;
} FpnCoff;

/* Placed object sections, loader symbol slots, and space for absolute address sites. */
typedef struct {
    const FpnCoff *link;
    FpnBuffer *const *groups;
    const FpnPlatformSymbol *symbols;
    size_t symbol_count;
    FpnBuffer *bases;
    FpnCode *bootstrap;
} FpnCoffRelocateWork;

_Static_assert(sizeof(FpnCoff) == 40 && offsetof(FpnCoff, count) == 8, "COFF link layout");
_Static_assert(sizeof(FpnCoffObject) == 48 && offsetof(FpnCoffObject, symbol_count) == 40, "COFF object layout");
_Static_assert(sizeof(FpnCoffSection) == 40 && offsetof(FpnCoffSection, group) == 32, "COFF section layout");
_Static_assert(sizeof(FpnCoffSymbol) == 64 && offsetof(FpnCoffSymbol, imported) == 56, "COFF symbol layout");
_Static_assert(sizeof(FpnBuffer) == 32 && offsetof(FpnBuffer, length) == 8, "COFF output buffer layout");
_Static_assert(sizeof(FpnCoffRelocateWork) == 48 && offsetof(FpnCoffRelocateWork, bases) == 32, "COFF relocation work layout");

/* Parse runtime and optional compiler object archives. Release partial results with fpn_coff_close. */
bool fpn_coff_open(FpnCoff *link, const FpnCode *code);
/* Read an object archive without building the symbol index. */
bool fpn_coff_archive(FpnCoff *link, FpnObjectBytes archive);
/* Free linker metadata. */
void fpn_coff_close(FpnCoff *link);
/* Register loader imports and place code and import jumps. */
bool fpn_coff_code(FpnCoff *link, FpnCode *code);
/* Append a group of object sections to a PE section, which starts at base. */
bool fpn_coff_place(FpnCoff *link, FpnCoffGroup group, FpnBuffer *data, uint32_t base);
/* Bind FPAS entry points and resolve section fixups. Append each absolute address RVA to bases. */
bool fpn_coff_relocate(const FpnCoff *link, FpnCode *code, FpnBuffer *groups[COFF_UNWIND + 1], FpnBuffer *bases);
/* Apply COFF object relocations in the C bootstrap. */
bool fpn_bootstrap_coff_relocations(const FpnCoffRelocateWork *work);
/* Identify the linker-provided image base symbol. */
bool fpn_coff_image_base(const FpnCoffSymbol *symbol);
/* Resolve a placed or common symbol within object. */
bool fpn_coff_local_address(const FpnCoffObject *object, const FpnCoffSymbol *symbol, uint32_t *rva);
/* Read the symbol of a relocation. A weak external with a strong definition keeps that definition.
 * Otherwise the auxiliary default symbol is returned. */
FpnCoffSymbol *fpn_coff_relocation_symbol(const FpnCoffObject *object, const uint8_t *relocation);
/* Resolve a Windows loader import and report whether it uses __imp_ indirection. */
bool fpn_coff_import(FpnCode *code, const char *name, size_t *index, bool *indirect);

/* Read an unaligned little-endian COFF field. */
uint16_t fpn_coff_u16(const uint8_t *bytes);
uint32_t fpn_coff_u32(const uint8_t *bytes);

#endif
