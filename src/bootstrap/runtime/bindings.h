/* [Documentation](../../../docs/pascal/program-structure/runtime/runtime-bindings.md#entry-bindings) */

#ifndef FPAS_RUNTIME_BINDINGS_H
#define FPAS_RUNTIME_BINDINGS_H

#include "ir/runtime_entries.h"

/* A native address and whether the executable overrides the bundled entry. */
typedef struct {
    uintptr_t address;
    bool custom;
} FpnRuntimeBinding;

_Static_assert(sizeof(FpnRuntimeBinding) == 16 && offsetof(FpnRuntimeBinding, custom) == 8,
               "FPAS runtime binding layout");

/* Bundled entries are initialized in the generated runtime object. */
extern FpnRuntimeBinding fpn_runtime_bindings[FPAS_RUNTIME_ENTRY_MAX + 1];

/* Install one verified application override before running the program. */
void fpn_use_runtime_hook(uint32_t entry, uintptr_t hook);

#endif
