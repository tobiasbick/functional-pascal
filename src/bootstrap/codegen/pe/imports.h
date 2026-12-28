/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#c-calls-from-runtime-routines) */

#ifndef FPAS_CODEGEN_PE_IMPORTS_H
#define FPAS_CODEGEN_PE_IMPORTS_H

#include "codegen/image.h"

/* One descriptor and two terminated thunk lists per library. Each symbol also
   needs a hint, two string terminators and up to eight bytes of padding. */
enum {
    FPN_PE_DESCRIPTOR_BYTES = 20,
    FPN_PE_THUNK_BYTES = 8,
    FPN_PE_IMPORT_OVERHEAD = FPN_PE_DESCRIPTOR_BYTES + 4 * FPN_PE_THUNK_BYTES
        + 2 + 2 + FPN_PE_THUNK_BYTES
};

/* Write one import descriptor per library. Set the address slots and descriptor table size. */
bool fpn_pe_imports(FpnCode *code, uint32_t rva, FpnBuffer *out, uint32_t *directory_size);

#endif
