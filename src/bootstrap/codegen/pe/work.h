/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#ifndef FPAS_CODEGEN_PE_WORK_H
#define FPAS_CODEGEN_PE_WORK_H

#include "codegen/image.h"

/* Sorted PE image addresses and the output capacity for the base relocation directory. */
typedef struct {
    const uint8_t *sites;
    size_t count;
    uint8_t *output;
    size_t capacity;
    size_t *written;
} FpnBaseRelocationWork;

/* Platform imports in registration order and zeroed storage for their PE loader tables. */
typedef struct {
    FpnPlatformSymbol *symbols;
    size_t count, rva;
    uint8_t *output;
    size_t capacity;
    size_t *written, *directory_size;
} FpnPeImportWork;

_Static_assert(sizeof(FpnBaseRelocationWork) == 40 && offsetof(FpnBaseRelocationWork, written) == 32,
               "Base relocation work layout");
_Static_assert(sizeof(FpnPlatformSymbol) == 56 && offsetof(FpnPlatformSymbol, symbol) == 24 &&
               offsetof(FpnPlatformSymbol, slot) == 48, "Platform symbol layout");
_Static_assert(sizeof(FpnPeImportWork) == 56 && offsetof(FpnPeImportWork, directory_size) == 48,
               "PE import work layout");

/* Write PE imports into work and return false if the directory does not fit. */
bool fpn_bootstrap_pe_imports(const FpnPeImportWork *work);
/* Encode the sorted sites in work and return false if the relocation directory does not fit. */
bool fpn_bootstrap_base_relocations(const FpnBaseRelocationWork *work);

#endif
