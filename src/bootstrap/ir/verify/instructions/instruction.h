/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_INSTRUCTION_H
#define FPAS_VERIFY_INSTRUCTION_H

#include "program.h"

/* Verify instruction at function-local pc in function. Refer to validated
   program tables and one flag byte per type descriptor in layouts. Return
   NULL on success or a borrowed diagnostic message. */
const char *fpas_verify_instruction(const FpasProgram *program, const FpasFunction *function,
                                       size_t pc, FpasInstruction instruction, const uint8_t *layouts);

/* Check instruction in function after register validation against program.
 * Return NULL on success or a borrowed diagnostic for invalid runtime operands.
 */
const char *fpas_verify_runtime_instruction(const FpasProgram *program, const FpasFunction *function,
                                             FpasInstruction instruction);

/* Return whether the validated callable signature implements the ownership contract of entry. */
bool fpas_runtime_entry_matches(const FpasSignature *signature, uint32_t entry);

/* Check a function whose flags include FPAS_FUNCTION_RUNTIME. Return NULL or a borrowed message. */
const char *fpas_verify_runtime_routine(const FpasProgram *program, const FpasFunction *function);

/* Reject a duplicated runtime entry and a bound routine that can reach its own import. */
FpasDiagnostic fpas_verify_runtime_entries(const FpasProgram *program);

#endif
