/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_PLACES_H
#define FPAS_VERIFY_PLACES_H

#include "program.h"

/* Check the place roles and types of instruction within function. program and
   its layouts supply the type descriptors and per-descriptor flags. Register
   operands have been bounds-checked. Return NULL or a borrowed diagnostic. */
const char *fpas_verify_place(const FpasProgram *program, const FpasFunction *function,
                                FpasInstruction instruction, const uint8_t *layouts);

/* Check whether the place borrowed at pc in function's code provably overlaps
   an active earlier borrow whose definition is visible from block start first.
   inputs counts captures and parameters. state is the initialized-register bitset.
   Initialize first_borrow to first
   for each block visit. Each check advances it past expired borrows.
   Charge comparisons against work. */
bool fpas_provable_overlap(const FpasInstruction *code, uint32_t inputs,
                           uint32_t first, uint32_t pc, const uint8_t *state,
                           uint32_t *first_borrow, size_t *work);

#endif
