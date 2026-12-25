/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_H
#define FPAS_VERIFY_H

#include "program.h"

/* Check the borrowed program tables before emission. For graph checks, unresolved
   flags each function with an unresolved indirect call, or is NULL without origin data.
   Return FPAS_OK or the first verification diagnostic. */
FpasDiagnostic fpas_verify_program(const FpasProgram *program, const bool *unresolved);

#endif
