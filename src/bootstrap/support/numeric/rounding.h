/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_NUMERIC_ROUNDING_H
#define FPAS_NUMERIC_ROUNDING_H

#include "numeric/bignum.h"
#include "numeric/real.h"

typedef struct {
    /* Radix of the target: 2 or 10. */
    unsigned int base;
    /* Significant digits in the radix. */
    unsigned int precision;
    /* Lowest exponent of the least significant digit. Smaller values round as subnormals. */
    int64_t min_exponent;
} FpasRounding;

typedef struct {
    /* Rounded coefficient, zero when the value rounds to zero. */
    FpasBits coefficient;
    /* Exponent of the least significant coefficient digit. */
    int64_t exponent;
} FpasRounded;

/* Round numerator / denominator * base^exponent to the nearest value with ties to even under rule.
 * Both magnitudes are unsigned and the denominator is nonzero. The result has at most precision digits
 * and an exponent of at least min_exponent. Report allocation failures. */
FpasNumberStatus fpas_round(const FpasRounding *rule, const FpasBig *numerator, const FpasBig *denominator,
    int64_t exponent, FpasRounded *out);

/* Round the signed quotient to binary format and pack it into out. Report overflow, and report
 * underflow to zero when zero_is_error is set. */
FpasNumberStatus fpas_round_binary(const FpasBinaryFormat *format, bool negative, const FpasBig *numerator,
    const FpasBig *denominator, int64_t exponent, bool zero_is_error, FpasBits *out);
/* Round the signed quotient, scaled by a power of ten, to a canonical runtime decimal in out. Report
 * overflow, and report underflow to zero when zero_is_error is set. */
FpasNumberStatus fpas_round_decimal(bool negative, const FpasBig *numerator, const FpasBig *denominator,
    int64_t exponent, bool zero_is_error, FpasBits *out);
/* Pack a signed zero of the binary format, the decimal format, or an integer type into out. */
FpasNumberStatus fpas_signed_zero(uint8_t type, bool negative, FpasBits *out);

/* Add, subtract, multiply, or divide finite left and right, scaled in the radix of the binary or decimal
 * type, and round the exact result to type in result. Underflow yields a signed zero. Report overflow,
 * a zero divisor, and unsupported opcodes. */
FpasNumberStatus fpas_scaled_arithmetic(uint8_t type, uint16_t opcode, FpasScaledValue left,
    FpasScaledValue right, FpasBits *result);

#endif
