/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_GRAPHS_H
#define FPAS_VERIFY_GRAPHS_H

#include "program.h"

/* Check capture and node descriptors, types, and acyclic dependencies in
   program. layouts is indexed by descriptor and work is the shared step
   budget. Return FPAS_OK or the first graph diagnostic. */
FpasDiagnostic fpas_verify_graphs(const FpasProgram *program, const uint8_t *layouts, size_t *work);

/* Check that the already-verified program graphs do not reach forbidden
   effects. Use the per-descriptor layouts and shared work budget. Return
   FPAS_OK or an effect, allocation, or verification-limit diagnostic.
   unresolved optionally marks functions with unresolved indirect calls. */
FpasDiagnostic fpas_verify_graph_effects(const FpasProgram *program, const uint8_t *layouts, size_t *work,
                                          const bool *unresolved);

/* Match RUN_GRAPH instruction in function against program's validated graph,
   including the capture and result register windows. Return NULL on success
   or a borrowed diagnostic message. */
const char *fpas_verify_graph_instruction(const FpasProgram *program, const FpasFunction *function,
                                            FpasInstruction instruction);

#endif
