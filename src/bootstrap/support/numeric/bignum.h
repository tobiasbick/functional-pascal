/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_NUMERIC_BIGNUM_H
#define FPAS_NUMERIC_BIGNUM_H

#include "program.h"

typedef struct {
    /* Little-endian limbs. The storage is local or owned, depending on owned. */
    uint64_t *limb;
    /* Significant limbs. Zero has no limbs and the highest used limb is nonzero. */
    size_t count;
    /* Limbs available in limb. */
    size_t capacity;
    /* Whether fpas_big_close releases limb. */
    bool owned;
} FpasBig;

/* Prepare out as zero with room for needed limbs. Use the local buffer of local_capacity limbs when it
 * is large enough, otherwise allocate. Return false when allocation fails. */
bool fpas_big_open(FpasBig *out, uint64_t *local, size_t local_capacity, size_t needed);
/* Release storage acquired by fpas_big_open. */
void fpas_big_close(FpasBig *value);

/* Store value in out. Return false when out has fewer than two limbs. */
bool fpas_big_set(FpasBig *out, FpasBits value);
/* Copy source into out. Return false when out is too small. */
bool fpas_big_copy(FpasBig *out, const FpasBig *source);
/* Return value as 128 bits in out, or false when it does not fit. */
bool fpas_big_bits_value(const FpasBig *value, FpasBits *out);
/* Test whether value is zero. */
bool fpas_big_is_zero(const FpasBig *value);
/* Return the number of significant bits in value. */
size_t fpas_big_bits(const FpasBig *value);
/* Return the ordering sign of left and right. */
int fpas_big_compare(const FpasBig *left, const FpasBig *right);

/* Multiply value by 2 to the power bits. Return false when the result does not fit. */
bool fpas_big_shift_left(FpasBig *value, size_t bits);
/* Divide value by 2 to the power bits, truncating. Return whether nonzero bits were discarded. */
bool fpas_big_shift_right(FpasBig *value, size_t bits);
/* Replace value with value * factor + addend. Return false when the result does not fit. */
bool fpas_big_multiply_add(FpasBig *value, uint64_t factor, uint64_t addend);
/* Multiply value by base to the power exponent for base 2 or 10. Return false when it does not fit. */
bool fpas_big_multiply_power(FpasBig *value, unsigned int base, size_t exponent);
/* Store left * right in out, which must not alias either operand. Return false when it does not fit. */
bool fpas_big_multiply(FpasBig *out, const FpasBig *left, const FpasBig *right);
/* Add addend to value. Return false when the sum does not fit. */
bool fpas_big_add(FpasBig *value, const FpasBig *addend);
/* Subtract subtrahend from value. The caller guarantees value >= subtrahend. */
void fpas_big_subtract(FpasBig *value, const FpasBig *subtrahend);
/* Divide value in place by divisor, which must be in 1 .. 2^32. Return the remainder. */
uint64_t fpas_big_divide_small(FpasBig *value, uint64_t divisor);
/* Divide numerator by nonzero divisor. On success, store the quotient in quotient and the remainder
 * in numerator. Return false, without changing numerator, when the quotient does not fit or temporary
 * storage is unavailable. */
bool fpas_big_divide(FpasBig *numerator, const FpasBig *divisor, FpasBig *quotient);

#endif
