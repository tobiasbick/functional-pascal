/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/rounding.h"
#include "numeric/integer.h"

#include <stdio.h>

#define DECIMAL_COEFFICIENT_HIGH_MASK ((UINT64_C(1) << 49) - 1)

FpasScaledValue fpas_decimal_unpack(FpasBits bits)
{
    return (FpasScaledValue){
        {bits.low, bits.high & DECIMAL_COEFFICIENT_HIGH_MASK},
        (int)((bits.high >> 49) & 0x3fff) + FPAS_DECIMAL_MIN_EXPONENT,
        (bits.high >> 63) != 0
    };
}

bool fpas_decimal_pack(FpasScaledValue value, FpasBits *result)
{
    const FpasBits largest = {UINT64_C(0x378d8e63ffffffff), UINT64_C(0x1ed09bead87c0)};
    const FpasIntegerType *uint128 = fpas_integer_type(FPAS_TYPE_UINT128);
    if (value.exponent < FPAS_DECIMAL_MIN_EXPONENT || value.exponent > FPAS_DECIMAL_MAX_EXPONENT ||
        fpas_integer_compare(uint128, value.coefficient, largest) > 0) {
        return false;
    }
    FpasBits quotient = value.coefficient;
    if ((quotient.low | quotient.high) == 0) {
        if (value.exponent != 0) {
            return false;
        }
    } else if (value.exponent != FPAS_DECIMAL_MAX_EXPONENT &&
               fpas_uint128_divide_small(&quotient, 10) == 0) {
        return false;
    }
    *result = value.coefficient;
    result->high |= (uint64_t)(value.exponent - FPAS_DECIMAL_MIN_EXPONENT) << 49;
    result->high |= (uint64_t)value.negative << 63;
    return true;
}

bool fpas_decimal_bits_valid(FpasBits bits)
{
    FpasBits packed;
    return fpas_decimal_pack(fpas_decimal_unpack(bits), &packed);
}

FpasNumberStatus fpas_decimal_operation(uint16_t opcode, FpasBits left,
                                        FpasBits right, FpasBits *result)
{
    if (opcode == FPAS_OP_NEG) {
        left.high ^= UINT64_C(1) << 63;
        *result = left;
        return FPAS_NUMBER_OK;
    }
    return fpas_scaled_arithmetic(FPAS_TYPE_DECIMAL, opcode, fpas_decimal_unpack(left),
                                  fpas_decimal_unpack(right), result);
}

void fpas_decimal_text(FpasBits bits, char text[FPAS_NUMBER_TEXT_SIZE])
{
    FpasScaledValue value = fpas_decimal_unpack(bits);
    char coefficient[FPAS_INTEGER_TEXT_SIZE];
    const FpasIntegerType *uint128 = fpas_integer_type(FPAS_TYPE_UINT128);
    const char *digits = fpas_integer_decimal(uint128, value.coefficient, coefficient);
    (void)snprintf(text, FPAS_NUMBER_TEXT_SIZE, "%s%se%d", value.negative ? "-" : "", digits, value.exponent);
}
