/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_SCALARS_H
#define FPAS_VERIFY_SCALARS_H

#include "program.h"

/* Check numeric, comparison, and conversion instruction operands. types is
   the current function's validated register type array, program supplies
   descriptors, and layouts holds their flags. Register operands are
   bounds-checked. Return NULL on success or a borrowed diagnostic message. */
const char *fpas_verify_scalar(const FpasProgram *program, const FpasTypeId *types,
                                 FpasInstruction instruction, const uint8_t *layouts);

#endif
