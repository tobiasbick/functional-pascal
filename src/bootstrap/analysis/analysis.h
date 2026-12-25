/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#analysis) */

#ifndef FPAS_BOOTSTRAP_ANALYSIS_H
#define FPAS_BOOTSTRAP_ANALYSIS_H

#include "compiler.h"

/* Check contracts, parallel computations and global initialization order in c. */
void check_effects(Compiler *c);
/* Check the count lowered functions for reachable exits without a result and report errors in c. */
void verify_returns(Compiler *c, Function **functions, Id count);
/* Return one arena-owned flag per emitted function in c with an unproven callable invocation. */
bool *unresolved_callable_functions(Compiler *c);
/* Return true if import matches a worker-safe math library, symbol, and signature in c. */
bool worker_math_import(Compiler *c, CImport import);

#endif
