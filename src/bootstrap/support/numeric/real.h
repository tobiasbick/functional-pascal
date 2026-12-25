/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_NUMERIC_REAL_H
#define FPAS_NUMERIC_REAL_H

#include "numeric/number.h"

typedef struct {
    /* Borrowed process-lifetime name of the binary format. */
    const char *name;
    /* Bits in the complete interchange encoding. */
    unsigned int width;
    /* Bits stored in the fraction field. */
    unsigned int fraction;
    /* Bits stored in the exponent field. */
    unsigned int exponent_bits;
    /* Bias applied to the encoded exponent of normal numbers. */
    int bias;
} FpasBinaryFormat;

typedef struct {
    /* Unsigned significand used with the exponent. */
    FpasBits coefficient;
    /* Signed scale in radix two or ten, depending on the adapter. */
    int exponent;
    /* Sign flag, retained for zero. */
    bool negative;
} FpasScaledValue;

/* Borrow the process-lifetime descriptor of binary float type, or return NULL for other primitive
 * types. */
const FpasBinaryFormat *fpas_binary_format(uint8_t type);
/* Check whether bits is a valid finite interchange value for format. */
bool fpas_binary_finite(const FpasBinaryFormat *format, FpasBits bits);
/* Decode valid finite bits as a binary coefficient, unbiased power-of-two scale, and sign. */
FpasScaledValue fpas_binary_unpack(const FpasBinaryFormat *format, FpasBits bits);
/* Pack the biased exponent field, stored fraction from coefficient, and negative sign into format.
 * The caller supplies validated field and coefficient values. */
FpasBits fpas_binary_pack(const FpasBinaryFormat *format, unsigned int field,
    FpasBits coefficient, bool negative);
/* Compute opcode on left and right of binary type, producing result only for a supported finite
 * operation. */
FpasNumberStatus fpas_binary_operation(uint16_t opcode, uint8_t type,
    FpasBits left, FpasBits right, FpasBits *result);
/* Write the hexadecimal interchange bits of value for format as terminated text. */
void fpas_binary_text(const FpasBinaryFormat *format, FpasBits value, char text[FPAS_NUMBER_TEXT_SIZE]);

/* Inclusive exponent range in the in-memory decimal128 coefficient representation. */
enum { FPAS_DECIMAL_MIN_EXPONENT = -6176, FPAS_DECIMAL_MAX_EXPONENT = 6111 };

/* Check that bits decodes to a finite canonical runtime decimal. */
bool fpas_decimal_bits_valid(FpasBits bits);
/* Pack a canonical finite decimal into result. Return false for an invalid coefficient, exponent,
 * or zero normalization. */
bool fpas_decimal_pack(FpasScaledValue value, FpasBits *result);
/* Extract the sign, decimal exponent, and coefficient from a runtime decimal value. */
FpasScaledValue fpas_decimal_unpack(FpasBits bits);
/* Apply opcode to left and right in the decimal128 arithmetic context. Write result on success or
 * diagnose failed arithmetic. */
FpasNumberStatus fpas_decimal_operation(uint16_t opcode, FpasBits left,
    FpasBits right, FpasBits *result);
/* Write bits as a signed coefficient and base-10 exponent in terminated text. */
void fpas_decimal_text(FpasBits bits, char text[FPAS_NUMBER_TEXT_SIZE]);

#endif
