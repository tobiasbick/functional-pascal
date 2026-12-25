/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_NATIVE_RUNTIME_OBJECT_H
#define FPAS_NATIVE_RUNTIME_OBJECT_H

#include "codegen/image.h"

#include <elf.h>

typedef struct {
    Elf64_Shdr input;
    const uint8_t *bytes;
    size_t output, symbol_base;
} FpnRuntimeSection;

typedef struct {
    Elf64_Sym input;
    const char *name;
    size_t jump, got, dynamic_index, definition;
    bool external, needs_got;
} FpnRuntimeSymbol;

/* Borrowed toolchain object and owned section and symbol mapping tables. */
typedef struct {
    size_t section_count, symbol_count, external_count, absolute_count;
    FpnRuntimeSection *sections;
    FpnRuntimeSymbol *symbols;
} FpnRuntimeObject;

/* Relocation input and the complete writable ELF file span. */
typedef struct {
    const FpnRuntimeObject *runtime;
    uint8_t *image;
    size_t extent;
} FpnElfRelocateWork;

_Static_assert(sizeof(FpnElfRelocateWork) == 24 && offsetof(FpnElfRelocateWork, extent) == 16,
               "ELF relocation work layout");
_Static_assert(sizeof(FpnRuntimeObject) == 48 && offsetof(FpnRuntimeObject, sections) == 32,
               "ELF object layout");
_Static_assert(sizeof(FpnRuntimeSection) == 88 && offsetof(FpnRuntimeSection, output) == 72,
               "ELF section layout");
_Static_assert(sizeof(FpnRuntimeSymbol) == 72 && offsetof(FpnRuntimeSymbol, external) == 64,
               "ELF symbol layout");

/* Read the runtime object. Release any partial result with fpn_runtime_close. */
bool fpn_runtime_open(FpnRuntimeObject *runtime, const FpnCode *code);
/* Emit executable sections and external call stubs, then bind native runtime calls. */
bool fpn_runtime_code(FpnRuntimeObject *runtime, FpnCode *code);
/* Emit writable sections, GOT entries for runtime and platform symbols, dynamic symbols and loader
 * relocations. */
bool fpn_runtime_data(FpnRuntimeObject *runtime, FpnCode *code, Elf64_Dyn dynamic[FPN_DYNAMIC_COUNT]);
/* Resolve relocation sites after all runtime sections and tables have file offsets. */
bool fpn_runtime_relocate(const FpnRuntimeObject *runtime, FpnCode *code);
/* Return the linked file offset of an ELF symbol, or zero when it has no placed definition. */
size_t fpn_runtime_symbol_offset(const FpnRuntimeObject *runtime, const FpnRuntimeSymbol *symbol);
/* Look up a dynamic symbol with exactly the supplied name. */
const FpnRuntimeSymbol *fpn_runtime_external(const FpnRuntimeObject *runtime, FpasString name);
/* CPU-specific ELF relocation and jump encoding. */
bool fpn_elf_relocation_uses_got(uint32_t type);
size_t fpn_elf_external_jump(FpnBuffer *file);
bool fpn_bootstrap_elf_relocations(const FpnElfRelocateWork *work);
/* Write ELF loader tables in the C bootstrap. */
bool fpn_bootstrap_elf_loader(FpnRuntimeObject *runtime, FpnCode *code, size_t extra, Elf64_Dyn *dynamic);
/* Free the owned section and symbol mapping tables. */
void fpn_runtime_close(FpnRuntimeObject *runtime);

#endif
