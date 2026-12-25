/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_OWNERSHIP_H
#define FPAS_VERIFY_OWNERSHIP_H

#include "program.h"

/* Check ownership operands for instruction in function within program.
   Use checked register indices and one layout byte per type descriptor.
   Return NULL on success or a borrowed diagnostic message. */
const char *fpas_verify_owner_instruction(const FpasProgram *program, const FpasFunction *function,
                                            FpasInstruction instruction, const uint8_t *layouts);

/* Fill offsets with the word range for each owner's moved-field bits, plus
   a final end offset. The buffer has function->register_count + 1 entries.
   Return false if the total would exceed capacity words or the work budget. */
bool fpas_moved_field_layout(const FpasProgram *program, const FpasFunction *function,
                                size_t *offsets, size_t capacity, size_t *work);

/* Apply checked instruction to the initialized-register bitset and owner state.
   state stores scope depth and entries, borrow origins, and moved-field words
   indexed by offsets. Offsets may be NULL when there are no field transfers.
   A NULL state means function has no owner registers. Charge the shared work
   budget and return NULL on success or a borrowed diagnostic message. */
const char *fpas_owner_flow(const FpasFunction *function, FpasInstruction instruction,
                               uint8_t *initialized, uint32_t *state, const size_t *offsets, size_t *work);

#endif
