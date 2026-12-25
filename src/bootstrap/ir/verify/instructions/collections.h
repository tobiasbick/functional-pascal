/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_COLLECTIONS_H
#define FPAS_VERIFY_COLLECTIONS_H

#include "program.h"

/* Return true if field has type expected in at least one layout of type. A NULL or
   unsupported descriptor returns false. */
bool fpas_verify_field(const FpasTypeDescriptor *type, uint32_t field, FpasTypeId expected);

/* Check collection instruction in function using program descriptors and
   per-descriptor layouts. The caller checks register operands first. Return
   NULL on success or a borrowed diagnostic message. */
const char *fpas_verify_collection(const FpasProgram *program, const FpasFunction *function,
                                      FpasInstruction instruction, const uint8_t *layouts);

#endif
