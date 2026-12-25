/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_FLOW_H
#define FPAS_VERIFY_FLOW_H

#include "program.h"

/* Check the instructions and control-flow states for function index in program.
   layouts has one flag byte per type descriptor. Charge work against the
   shared allowance and return the first diagnostic or FPAS_OK. */
FpasDiagnostic fpas_verify_function(const FpasProgram *program, size_t index, size_t *work,
                                         const uint8_t *layouts);

#endif
