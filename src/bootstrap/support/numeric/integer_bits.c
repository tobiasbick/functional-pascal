/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/integer.h"

static FpasBits narrow(FpasBits bits, unsigned int width)
{
    if (width <= 64) {
        bits.high = 0;
        if (width < 64) {
            bits.low &= (UINT64_C(1) << width) - 1;
        }
    }
    return bits;
}

static FpasBits bits_not(FpasBits value, unsigned int width)
{
    value.low = ~value.low;
    value.high = ~value.high;
    return narrow(value, width);
}

static FpasBits bits_combine(FpasBits left, FpasBits right, unsigned int width, uint16_t opcode)
{
    FpasBits value;
    if (opcode == FPAS_OP_BIT_AND) {
        value.low = left.low & right.low;
        value.high = left.high & right.high;
    } else if (opcode == FPAS_OP_BIT_OR) {
        value.low = left.low | right.low;
        value.high = left.high | right.high;
    } else {
        value.low = left.low ^ right.low;
        value.high = left.high ^ right.high;
    }
    return narrow(value, width);
}

/* count is 1..127. A 64-bit shift is expressed by moving one half into the other. */
static FpasBits shift_left(FpasBits value, uint8_t count)
{
    if (count >= 64) {
        return (FpasBits){0, value.low << (count - 64)};
    }
    return (FpasBits){
        value.low << count,
        (value.high << count) | (value.low >> (64 - count))
    };
}

static FpasBits shift_right(FpasBits value, uint8_t count)
{
    if (count >= 64) {
        return (FpasBits){value.high >> (count - 64), 0};
    }
    return (FpasBits){
        (value.low >> count) | (value.high << (64 - count)),
        value.high >> count
    };
}

static bool shift_count(FpasBits count, unsigned int width, uint8_t *out)
{
    if (count.high != 0 || count.low >= width) {
        return false;
    }
    *out = (uint8_t)count.low;
    return true;
}

FpasIntegerStatus fpas_integer_bits(uint16_t opcode, const FpasIntegerType *type,
                                         FpasBits left, FpasBits right, FpasBits *result)
{
    unsigned int width = type->width;
    left = narrow(left, width);
    right = narrow(right, width);

    switch (opcode) {
    case FPAS_OP_BIT_NOT:
        *result = bits_not(left, width);
        return FPAS_INTEGER_OK;
    case FPAS_OP_BIT_AND:
    case FPAS_OP_BIT_OR:
    case FPAS_OP_BIT_XOR:
        *result = bits_combine(left, right, width, opcode);
        return FPAS_INTEGER_OK;
    case FPAS_OP_SHL:
    case FPAS_OP_SHR: {
        uint8_t count;
        if (!shift_count(right, width, &count)) {
            return FPAS_INTEGER_OUT_OF_RANGE;
        }
        FpasBits shifted = count == 0 ? left :
                             opcode == FPAS_OP_SHL ? shift_left(left, count) : shift_right(left, count);
        *result = narrow(shifted, width);
        return FPAS_INTEGER_OK;
    }
    default:
        return FPAS_INTEGER_OUT_OF_RANGE;
    }
}
