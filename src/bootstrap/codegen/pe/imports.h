/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#c-calls-from-runtime-routines) */

#ifndef FPAS_CODEGEN_PE_IMPORTS_H
#define FPAS_CODEGEN_PE_IMPORTS_H

#include "codegen/image.h"

/* Write one import descriptor per library. Set the address slots and descriptor table size. */
bool fpn_pe_imports(FpnCode *code, uint32_t rva, FpnBuffer *out, uint32_t *directory_size);

#endif
