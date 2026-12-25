/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/rounding.h"

#include <inttypes.h>
#include <stdio.h>

const FpasBinaryFormat *fpas_binary_format(uint8_t type)
{
    static const FpasBinaryFormat formats[] = {
        {"float16", 16, 10, 5, 15}, {"float32", 32, 23, 8, 127},
        {"float64", 64, 52, 11, 1023}, {"float128", 128, 112, 15, 16383}
    };
    if (type < FPAS_TYPE_FLOAT16 || type > FPAS_TYPE_FLOAT128) {
        return NULL;
    }
    return &formats[type - FPAS_TYPE_FLOAT16];
}

static unsigned int field_shift(const FpasBinaryFormat *format)
{
    return format->width == 128 ? format->fraction - 64 : format->fraction;
}

static uint64_t mask(unsigned int width)
{
    return (UINT64_C(1) << width) - 1;
}

static uint64_t leading_limb(const FpasBinaryFormat *format, FpasBits bits)
{
    return format->width == 128 ? bits.high : bits.low;
}

bool fpas_binary_finite(const FpasBinaryFormat *format, FpasBits bits)
{
    uint64_t leading = leading_limb(format, bits);
    if ((format->width != 128 && bits.high != 0) ||
        (format->width < 64 && leading > mask(format->width))) {
        return false;
    }
    uint64_t infinity = mask(format->exponent_bits);
    return ((leading >> field_shift(format)) & infinity) != infinity;
}

FpasScaledValue fpas_binary_unpack(const FpasBinaryFormat *format, FpasBits bits)
{
    unsigned int shift = field_shift(format);
    uint64_t leading = leading_limb(format, bits);
    int field = (int)((leading >> shift) & mask(format->exponent_bits));
    uint64_t fraction = leading & mask(shift);
    if (field != 0) {
        fraction |= UINT64_C(1) << shift;
    }
    return (FpasScaledValue){
        .coefficient = format->width == 128 ?
            (FpasBits){bits.low, fraction} : (FpasBits){fraction, 0},
        .exponent = (field == 0 ? 1 : field) - format->bias - (int)format->fraction,
        .negative = (leading >> (shift + format->exponent_bits)) != 0
    };
}

FpasBits fpas_binary_pack(const FpasBinaryFormat *format, unsigned int field,
    FpasBits coefficient, bool negative)
{
    unsigned int shift = field_shift(format);
    uint64_t sign = (uint64_t)negative << (shift + format->exponent_bits);
    uint64_t leading = sign | (uint64_t)field << shift | (leading_limb(format, coefficient) & mask(shift));
    return format->width == 128 ? (FpasBits){coefficient.low, leading} : (FpasBits){leading, 0};
}

static FpasBits magnitude_bits(const FpasBinaryFormat *format, FpasBits bits)
{
    if (format->width == 128) {
        bits.high &= UINT64_MAX >> 1;
    } else {
        bits.low &= mask(format->width - 1);
    }
    return bits;
}

static bool is_zero(FpasBits bits)
{
    return (bits.low | bits.high) == 0;
}

FpasNumberStatus fpas_binary_operation(uint16_t opcode, uint8_t type, FpasBits left,
                                       FpasBits right, FpasBits *result)
{
    const FpasBinaryFormat *format = fpas_binary_format(type);
    if (format == NULL) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    if (opcode == FPAS_OP_NEG) {
        if (type == FPAS_TYPE_FLOAT128) {
            left.high ^= UINT64_C(1) << 63;
        } else {
            left.low ^= UINT64_C(1) << (format->width - 1);
        }
        *result = left;
        return FPAS_NUMBER_OK;
    }
    if (opcode == FPAS_OP_DIV && is_zero(magnitude_bits(format, right))) {
        return FPAS_NUMBER_DIVIDE_BY_ZERO;
    }
    if (!fpas_binary_finite(format, left) || !fpas_binary_finite(format, right)) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    return fpas_scaled_arithmetic(type, opcode, fpas_binary_unpack(format, left),
                                  fpas_binary_unpack(format, right), result);
}

void fpas_binary_text(const FpasBinaryFormat *format, FpasBits value, char text[FPAS_NUMBER_TEXT_SIZE])
{
    if (format->width == 128) {
        (void)snprintf(text, FPAS_NUMBER_TEXT_SIZE, "0x%016" PRIx64 "%016" PRIx64, value.high, value.low);
    } else {
        (void)snprintf(text, FPAS_NUMBER_TEXT_SIZE, "0x%0*" PRIx64, (int)(format->width / 4), value.low);
    }
}
