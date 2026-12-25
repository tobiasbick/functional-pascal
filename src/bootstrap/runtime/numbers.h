/* [Documentation](../../../docs/pascal/program-structure/compiler/native-numerics.md) */

#ifndef FPAS_NATIVE_NUMBERS_H
#define FPAS_NATIVE_NUMBERS_H

#include "ir/program.h"

/* Recognize numbers that use a managed cell in the native frame. */
static inline bool fpn_boxed_type(FpasTypeId id)
{
    return id == FPAS_TYPE_INT128 || id == FPAS_TYPE_UINT128 ||
           id == FPAS_TYPE_FLOAT128 || id == FPAS_TYPE_DECIMAL;
}

/* Return true for a binary float stored as raw bits in one word. */
static inline bool fpn_word_float(FpasTypeId id)
{
    return id == FPAS_TYPE_FLOAT16 || id == FPAS_TYPE_FLOAT32 || id == FPAS_TYPE_FLOAT64;
}

/* Return true for numeric operations dispatched through the runtime. */
static inline bool fpn_runtime_number(FpasTypeId id)
{
    return fpn_boxed_type(id) || id == FPAS_TYPE_FLOAT16 || id == FPAS_TYPE_FLOAT32;
}

#endif
