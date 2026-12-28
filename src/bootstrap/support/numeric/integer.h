/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_NUMERIC_INTEGER_H
#define FPAS_NUMERIC_INTEGER_H

#include "program.h"

typedef struct {
    /* Borrowed static language name. */
    const char *name;
    /* Encoded integer width in bits. */
    unsigned int width;
    /* Whether the highest encoded bit represents the sign. */
    bool is_signed;
} FpasIntegerType;

typedef enum {
    /* Operation wrote a representable result. */
    FPAS_INTEGER_OK,
    /* Unsupported operation or result outside the type's range. */
    FPAS_INTEGER_OUT_OF_RANGE,
    /* Zero divisor for integer division or remainder. */
    FPAS_INTEGER_DIVIDE_BY_ZERO
} FpasIntegerStatus;

/* Capacity needed for a decimal integer, including sign and terminator. */
enum { FPAS_INTEGER_TEXT_SIZE = 41 };

/* Borrow the process-lifetime format for a primitive integer type ID, or return NULL for another
 * type. */
const FpasIntegerType *fpas_integer_type(uint8_t type);
/* Mask bits to the storage width of an integer type (1..128 bits). */
static inline FpasBits fpas_integer_narrow(FpasBits bits, unsigned int width)
{
    if (width <= 64) {
        bits.high = 0;
        if (width < 64) {
            bits.low &= (UINT64_C(1) << width) - 1;
        }
    }
    return bits;
}

/* Check that bits uses only the storage width defined by type. */
bool fpas_integer_bits_valid(const FpasIntegerType *type, FpasBits bits);

/* Compute opcode on encoded left and right operands for type. Write result on success and
 * distinguish overflow from division by zero. */
FpasIntegerStatus fpas_integer_operation(uint16_t opcode, const FpasIntegerType *type,
                                              FpasBits left, FpasBits right, FpasBits *result);
/* Apply a bitwise or shift opcode to encoded left and right. Write result only on success.
 * Shift counts outside 0 .. width-1 fail. */
FpasIntegerStatus fpas_integer_bits(uint16_t opcode, const FpasIntegerType *type,
                                         FpasBits left, FpasBits right, FpasBits *result);
/* Pack an unsigned magnitude and sign into result for type. Return false if the combined value does
 * not fit. */
bool fpas_integer_from_magnitude(const FpasIntegerType *type, FpasBits magnitude,
                                     bool negative, FpasBits *result);
/* Divide the unsigned 128-bit value in place by nonzero divisor. Return the remainder. */
uint32_t fpas_uint128_divide_small(FpasBits *value, uint32_t divisor);
/* Convert encoded value from source to target, writing result only when representable. */
bool fpas_integer_convert(const FpasIntegerType *source, const FpasIntegerType *target,
                            FpasBits value, FpasBits *result);
/* Compare encoded left and right using type's width and signedness. Return the ordering sign. */
int fpas_integer_compare(const FpasIntegerType *type, FpasBits left, FpasBits right);
/* Format value of type as decimal in text. Return a borrowed pointer to the sign or first digit
 * within text. */
const char *fpas_integer_decimal(const FpasIntegerType *type, FpasBits value,
                                    char text[FPAS_INTEGER_TEXT_SIZE]);

#endif
