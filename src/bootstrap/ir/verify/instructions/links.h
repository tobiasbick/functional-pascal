/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_LINKS_H
#define FPAS_VERIFY_LINKS_H

#include "program.h"

/* Check call, closure, or global linkage for instruction in function.
   program and layouts hold validated descriptors and ownership flags.
   Closure and global register operands are checked by the caller.
   Return NULL on success or a borrowed diagnostic message. */
const char *fpas_verify_link(const FpasProgram *program, const FpasFunction *function,
                               FpasInstruction instruction, const uint8_t *layouts);

#endif
