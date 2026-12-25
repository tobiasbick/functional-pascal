/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#generics) */

#ifndef FPAS_BOOTSTRAP_INFERENCE_H
#define FPAS_BOOTSTRAP_INFERENCE_H

#include "lowering/emit.h"

/* Match formal type shapes against an actual type, filling empty inferred bindings. */
void infer_type(Compiler *c, TypeBindings *bindings, Id formal, Id actual, Position pos);
/* As above, allowing unresolved parameters in context to be filled by other evidence. */
void infer_context(Generator *g, TypeBindings *bindings, Id formal, Id actual, Position pos);
/* Allocate and initialize the argument vector for a parameter list. */
TypeBindings inference_bindings(Compiler *c, TypeParameters parameters, const TypeBindings *parent);
/* Determine whether every parameter has a binding, diagnosing an unresolved argument when required. */
bool complete_inference(Compiler *c, TypeBindings *bindings, Position pos, bool probe);
/* Infer argument types in two passes so concrete types take precedence over literal defaults. */
void infer_arguments(Generator *g, TypeBindings *bindings, Expr *call, Field *fields,
                     Id count, Id offset);

#endif
