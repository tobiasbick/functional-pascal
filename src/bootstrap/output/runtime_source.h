/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#ifndef FPAS_BOOTSTRAP_RUNTIME_SOURCE_H
#define FPAS_BOOTSTRAP_RUNTIME_SOURCE_H

#include "ir/program.h"

/* Emit direct C routines for the verified raw runtime module at output. */
bool write_runtime_source(const FpasProgram *program, const char *output);

#endif
