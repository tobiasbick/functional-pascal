/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#reflection) */

#ifndef FPAS_BOOTSTRAP_REFLECTION_H
#define FPAS_BOOTSTRAP_REFLECTION_H

#include "lowering/emit.h"

typedef VECTOR(Value) ReflectionValues;

/* Emit an aggregate or option containing validated values. */
Value reflection_aggregate(Generator *g, Id type, const Value *values, Id count);
Value reflection_option(Generator *g, Id type, Value item);
/* Intern a declaration name qualified by its source unit when applicable. */
Id reflection_name(Compiler *c, Unit *unit, Id name);

#endif
