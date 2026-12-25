/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/rounding.h"

enum {
    /* Limbs for a 128-bit coefficient scaled by up to 2^240 or 10^72, with carry. */
    SUM_LIMBS = 8
};

static bool is_zero(FpasBits bits)
{
    return (bits.low | bits.high) == 0;
}

static FpasNumberStatus round_to(uint8_t type, bool negative, const FpasBig *numerator,
    const FpasBig *denominator, int64_t exponent, FpasBits *result)
{
    if (type == FPAS_TYPE_DECIMAL) {
        return fpas_round_decimal(negative, numerator, denominator, exponent, false, result);
    }
    return fpas_round_binary(fpas_binary_format(type), negative, numerator, denominator, exponent, false, result);
}

/* Add two nonzero values. Return an exact zero sum as positive zero, as round-to-nearest requires. */
static FpasNumberStatus add(uint8_t type, FpasScaledValue left, FpasScaledValue right, FpasBits *result)
{
    /* A lower operand entirely below this many digits of the higher operand only sets the sticky
     * digits of the sum, so it is replaced by one unit at that position. */
    const unsigned int base = type == FPAS_TYPE_DECIMAL ? 10 : 2;
    const int separation = base == 10 ? 72 : 240;
    if (left.exponent < right.exponent) {
        FpasScaledValue swap = left;
        left = right;
        right = swap;
    }
    if ((int64_t)left.exponent - right.exponent > separation) {
        right.coefficient = (FpasBits){1, 0};
        right.exponent = left.exponent - separation;
    }

    uint64_t storage[3][SUM_LIMBS];
    FpasBig high = {storage[0], 0, SUM_LIMBS, false};
    FpasBig low = {storage[1], 0, SUM_LIMBS, false};
    FpasBig one = {storage[2], 0, SUM_LIMBS, false};
    if (!fpas_big_set(&high, left.coefficient) || !fpas_big_set(&low, right.coefficient) ||
        !fpas_big_set(&one, (FpasBits){1, 0}) ||
        !fpas_big_multiply_power(&high, base, (size_t)(left.exponent - right.exponent))) {
        return FPAS_NUMBER_MEMORY;
    }

    bool negative = left.negative;
    if (left.negative == right.negative) {
        if (!fpas_big_add(&high, &low)) {
            return FPAS_NUMBER_MEMORY;
        }
        return round_to(type, negative, &high, &one, right.exponent, result);
    }
    int order = fpas_big_compare(&high, &low);
    if (order == 0) {
        return fpas_signed_zero(type, false, result);
    }
    if (order < 0) {
        fpas_big_subtract(&low, &high);
        return round_to(type, right.negative, &low, &one, right.exponent, result);
    }
    fpas_big_subtract(&high, &low);
    return round_to(type, negative, &high, &one, right.exponent, result);
}

FpasNumberStatus fpas_scaled_arithmetic(uint8_t type, uint16_t opcode, FpasScaledValue left,
    FpasScaledValue right, FpasBits *result)
{
    if (opcode == FPAS_OP_SUB) {
        right.negative = !right.negative;
        opcode = FPAS_OP_ADD;
    }
    bool left_zero = is_zero(left.coefficient);
    bool right_zero = is_zero(right.coefficient);
    bool product_sign = left.negative != right.negative;

    uint64_t storage[3][SUM_LIMBS];
    FpasBig first = {storage[0], 0, SUM_LIMBS, false};
    FpasBig second = {storage[1], 0, SUM_LIMBS, false};
    FpasBig product = {storage[2], 0, SUM_LIMBS, false};
    (void)fpas_big_set(&first, left.coefficient);
    (void)fpas_big_set(&second, right.coefficient);
    (void)fpas_big_set(&product, (FpasBits){1, 0});

    switch (opcode) {
    case FPAS_OP_ADD:
        if (left_zero && right_zero) {
            return fpas_signed_zero(type, left.negative && right.negative, result);
        }
        if (left_zero) {
            return round_to(type, right.negative, &second, &product, right.exponent, result);
        }
        if (right_zero) {
            return round_to(type, left.negative, &first, &product, left.exponent, result);
        }
        return add(type, left, right, result);
    case FPAS_OP_MUL:
        if (left_zero || right_zero) {
            return fpas_signed_zero(type, product_sign, result);
        }
        if (!fpas_big_multiply(&product, &first, &second)) {
            return FPAS_NUMBER_MEMORY;
        }
        (void)fpas_big_set(&second, (FpasBits){1, 0});
        return round_to(type, product_sign, &product, &second, (int64_t)left.exponent + right.exponent, result);
    case FPAS_OP_DIV:
        if (right_zero) {
            return FPAS_NUMBER_DIVIDE_BY_ZERO;
        }
        if (left_zero) {
            return fpas_signed_zero(type, product_sign, result);
        }
        return round_to(type, product_sign, &first, &second, (int64_t)left.exponent - right.exponent, result);
    default:
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
}
