/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#ifndef FPAS_BOOTSTRAP_RUNTIME_INTERNAL_H
#define FPAS_BOOTSTRAP_RUNTIME_INTERNAL_H

#include "ir/program.h"
#include <stdio.h>

/* Borrow the output stream and verified program during C source generation. */
typedef struct {
    FILE *stream;
    const FpasProgram *program;
} Source;

/* Seed required with exports and bindings, and terminal with non-returning ABI routines.
 * The analysis sets required for direct callees and callbacks and returns for reachable exits.
 */
typedef struct {
    bool required, terminal, returns;
    size_t waiting; /* One-based queue index of the first suspended call, or zero. */
} SourceRoutine;

/* Mark live instructions and routines in a verified program. Both arrays start zeroed
 * except for the seeds above. Return false if the work queue cannot be allocated.
 */
bool fpn_source_reachability(const FpasProgram *program, SourceRoutine *routines, bool *live);

/* Return the C spelling of type, or NULL for an unsupported scalar. */
const char *fpn_source_c_type(FpasTypeId type);
/* Write the name of routine index to the stream in source. */
void fpn_source_routine_name(const Source *source, uint32_t index);
/* Emit op at pc in fn to source. If no_return is set, void returns are unreachable.
 * Return false for unsupported instructions.
 */
bool fpn_source_instruction(const Source *source, const FpasFunction *fn, FpasInstruction op,
                            uint32_t pc, bool no_return);

#endif
