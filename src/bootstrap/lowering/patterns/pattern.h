/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#pattern-matching) */

#ifndef FPAS_BOOTSTRAP_PATTERN_H
#define FPAS_BOOTSTRAP_PATTERN_H

#include "lowering/emit.h"
#include "numeric/integer.h"

/* Inclusive bounds in the matched type's storage. Strings store interned IDs and fieldless enums
 * store signed backing ordinals.
 */
typedef struct { FpasBits low, high; } PatternRange;

/* A typed pattern, normalized to declaration order for payloads. */
typedef struct Pattern {
    enum { MATCH_ANY, MATCH_BIND, MATCH_RANGE, MATCH_VARIANT } kind;
    Id type;
    Position pos;
    union {
        Id name;
        PatternRange range;
        struct { Id tag, count; struct Pattern *fields; } variant;
    } as;
} Pattern;

/* A case binding and the destination shared by all alternatives of its arm. */
typedef struct {
    Id name, type, reg;
    Position pos;
} PatternBinding;
typedef VECTOR(PatternBinding) PatternBindings;
typedef VECTOR(const Pattern *) PatternList;

/* Return the integer format for storage, or NULL for a non-integer type. */
const FpasIntegerType *integer_storage(Id storage);
/* Return whether this type is an enum with backing ordinals and no payload fields. */
bool pattern_ordinal_enum(const Type *type);
/* Return whether a value of type can be used as the subject of an arm or an is test. */
bool pattern_subject(Compiler *c, Id type);
/* Resolve and validate source as a typed pattern for subject. */
Pattern resolve_pattern(Generator *g, Expr *source, Id subject);
/* Compare scalar endpoints in the matched type. */
int pattern_order(Compiler *c, Id type, FpasBits left, FpasBits right);
/* Return the next representable scalar value. Return false after the largest integer. */
bool pattern_successor(Compiler *c, Id type, FpasBits value, FpasBits *next);
/* Return the full numeric or boolean domain when known. */
bool pattern_domain(Compiler *c, Id type, PatternRange *domain);
/* Return whether the union of earlier labels includes every value in wanted. */
bool pattern_covered(Compiler *c, const Pattern *wanted, const PatternList *earlier, size_t *work);
/* Emit tests and writes to the arm's shared bindings. Append failed branches to misses. */
void emit_pattern(Generator *g, const Pattern *pattern, Value subject, Jumps *misses,
                  const PatternBindings *bindings);
/* Collect and validate distinct names bound by a pattern. */
void pattern_bindings(Compiler *c, const Pattern *pattern, PatternBindings *bindings);
/* Return the slot description for name in bindings, or NULL if absent. */
const PatternBinding *pattern_binding(const PatternBindings *bindings, Id name);

#endif
