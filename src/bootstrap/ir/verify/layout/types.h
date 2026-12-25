/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_VERIFY_TYPES_H
#define FPAS_VERIFY_TYPES_H

#include "program.h"

/* Validate the program's table bounds, entries, signatures, and registers.
   Return FPAS_OK or the first descriptor diagnostic. */
FpasDiagnostic fpas_verify_descriptors(const FpasProgram *program);

/* Check finite values and propagate owner and callable flags through the
   validated program descriptors. On success, out receives an owned flag array with
   one entry per descriptor; the caller frees it. On failure, return a
   diagnostic and leave out unchanged. */
FpasDiagnostic fpas_verify_type_layouts(const FpasProgram *program, uint8_t **out);

/* Flags inherited through a descriptor's stored child types. */
enum {
    FPAS_LAYOUT_CALLABLE = 1, /* Callable value or containing layout. */
    FPAS_LAYOUT_OWNER = 2     /* Owned value or containing layout. */
};

/* Read the stored flags for a validated type index; primitives have no flags.
   layouts has one byte per descriptor. */
static inline unsigned int fpas_layout_flags(const uint8_t *layouts, FpasTypeId type)
{
    return type >= FPAS_FIRST_DESCRIPTOR ? layouts[type - FPAS_FIRST_DESCRIPTOR] : 0;
}

/* Report whether validated type can hold an owner according to layouts. */
static inline bool fpas_layout_owns(const uint8_t *layouts, FpasTypeId type)
{
    return (fpas_layout_flags(layouts, type) & FPAS_LAYOUT_OWNER) != 0;
}

/* Return the number of distinct storage layouts in type. */
static inline uint32_t fpas_stored_layout_count(const FpasTypeDescriptor *type)
{
    if (type->kind == FPAS_TYPE_KIND_ARRAY || type->kind == FPAS_TYPE_KIND_DICTIONARY ||
        type->kind == FPAS_TYPE_KIND_RECORD) {
        return 1;
    }
    return fpas_variant_count(type);
}

/* Return the number of child type slots in layout of type. */
static inline uint32_t fpas_stored_slot_count(const FpasTypeDescriptor *type, uint32_t layout)
{
    if (type->kind == FPAS_TYPE_KIND_ARRAY) {
        return 1;
    }
    if (type->kind == FPAS_TYPE_KIND_DICTIONARY) {
        return 2;
    }
    return fpas_field_count(type, layout);
}

/* Return whether type can designate a value in program. */
bool fpas_verify_value_type(const FpasProgram *program, FpasTypeId type);
/* Validate non-callable descriptor type against program, decrementing the
   remaining cumulative field and variant budgets. Return NULL on success or
   a borrowed diagnostic message. */
const char *fpas_verify_value_descriptor(const FpasProgram *program, const FpasTypeDescriptor *type,
                                            size_t *field_budget, size_t *variant_budget);

#endif
