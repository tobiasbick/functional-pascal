/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/integer.h"

typedef struct {
    FpasBits magnitude;
    bool negative;
} SignedMagnitude;

const FpasIntegerType *fpas_integer_type(uint8_t type)
{
    static const FpasIntegerType types[] = {
        {"int8", 8, true}, {"int16", 16, true}, {"int32", 32, true},
        {"int64", 64, true}, {"int128", 128, true},
        {"uint8", 8, false}, {"uint16", 16, false}, {"uint32", 32, false},
        {"uint64", 64, false}, {"uint128", 128, false}
    };
    if (type < FPAS_TYPE_INT8 || type > FPAS_TYPE_UINT128) {
        return NULL;
    }
    return &types[type - FPAS_TYPE_INT8];
}

static bool zero(FpasBits bits)
{
    return bits.low == 0 && bits.high == 0;
}

static int compare_bits(FpasBits left, FpasBits right)
{
    if (left.high != right.high) {
        return left.high < right.high ? -1 : 1;
    }
    return (left.low > right.low) - (left.low < right.low);
}

static FpasBits power_of_two(unsigned int exponent)
{
    if (exponent < 64) {
        return (FpasBits){.low = UINT64_C(1) << exponent};
    }
    return (FpasBits){.high = UINT64_C(1) << (exponent - 64)};
}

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

bool fpas_integer_bits_valid(const FpasIntegerType *type, FpasBits bits)
{
    return compare_bits(narrow(bits, type->width), bits) == 0;
}

static FpasBits subtract_bits(FpasBits left, FpasBits right)
{
    return (FpasBits){left.low - right.low,
                       left.high - right.high - (left.low < right.low)};
}

static SignedMagnitude unpack(const FpasIntegerType *type, FpasBits bits)
{
    bool negative = type->is_signed && compare_bits(bits, power_of_two(type->width - 1)) >= 0;
    FpasBits magnitude = negative ? narrow(subtract_bits((FpasBits){0}, bits), type->width) : bits;
    return (SignedMagnitude){magnitude, negative};
}

static bool pack(const FpasIntegerType *type, SignedMagnitude value, FpasBits *result)
{
    bool negative = value.negative && !zero(value.magnitude);
    if (negative) {
        if (!type->is_signed || compare_bits(value.magnitude, power_of_two(type->width - 1)) > 0) {
            return false;
        }
        *result = narrow(subtract_bits((FpasBits){0}, value.magnitude), type->width);
        return true;
    }

    unsigned int value_bits = type->width - (type->is_signed ? 1u : 0u);
    if (value_bits < 128 && compare_bits(value.magnitude, power_of_two(value_bits)) >= 0) {
        return false;
    }
    *result = value.magnitude;
    return true;
}

bool fpas_integer_from_magnitude(const FpasIntegerType *type, FpasBits magnitude,
                                     bool negative, FpasBits *result)
{
    return pack(type, (SignedMagnitude){magnitude, negative}, result);
}

bool fpas_integer_convert(const FpasIntegerType *source, const FpasIntegerType *target,
                            FpasBits value, FpasBits *result)
{
    return pack(target, unpack(source, value), result);
}

int fpas_integer_compare(const FpasIntegerType *type, FpasBits left, FpasBits right)
{
    SignedMagnitude a = unpack(type, left);
    SignedMagnitude b = unpack(type, right);
    if (a.negative != b.negative) {
        return a.negative ? -1 : 1;
    }
    int relation = compare_bits(a.magnitude, b.magnitude);
    return a.negative ? -relation : relation;
}

static bool sum(SignedMagnitude left, SignedMagnitude right, SignedMagnitude *result)
{
    if (left.negative != right.negative) {
        if (compare_bits(left.magnitude, right.magnitude) < 0) {
            SignedMagnitude swap = left;
            left = right;
            right = swap;
        }
        *result = (SignedMagnitude){subtract_bits(left.magnitude, right.magnitude), left.negative};
        return true;
    }

    uint64_t low = left.magnitude.low + right.magnitude.low;
    uint64_t high = left.magnitude.high + right.magnitude.high;
    uint64_t carry = low < left.magnitude.low;
    if (high < left.magnitude.high || high + carry < high) {
        return false;
    }
    *result = (SignedMagnitude){{low, high + carry}, left.negative};
    return true;
}

static void split_limbs(FpasBits bits, uint32_t limbs[4])
{
    limbs[0] = (uint32_t)bits.low;
    limbs[1] = (uint32_t)(bits.low >> 32);
    limbs[2] = (uint32_t)bits.high;
    limbs[3] = (uint32_t)(bits.high >> 32);
}

static FpasBits join_limbs(const uint32_t limbs[4])
{
    return (FpasBits){
        limbs[0] | (uint64_t)limbs[1] << 32,
        limbs[2] | (uint64_t)limbs[3] << 32
    };
}

static uint32_t divide_limbs_small(uint32_t limbs[4], uint32_t divisor)
{
    uint64_t remainder = 0;
    for (size_t index = 4; index-- != 0;) {
        uint64_t dividend = (remainder << 32) | limbs[index];
        limbs[index] = (uint32_t)(dividend / divisor);
        remainder = dividend % divisor;
    }
    return (uint32_t)remainder;
}

uint32_t fpas_uint128_divide_small(FpasBits *value, uint32_t divisor)
{
    uint32_t limbs[4];
    split_limbs(*value, limbs);
    uint32_t remainder = divide_limbs_small(limbs, divisor);
    *value = join_limbs(limbs);
    return remainder;
}

static bool multiply(SignedMagnitude left, SignedMagnitude right, SignedMagnitude *result)
{
    uint32_t a[4], b[4], product[8] = {0};
    split_limbs(left.magnitude, a);
    split_limbs(right.magnitude, b);
    /* A limb product plus the existing limb and carry fits exactly in uint64_t. */
    for (size_t row = 0; row < 4; ++row) {
        uint64_t carry = 0;
        for (size_t column = 0; column < 4; ++column) {
            size_t index = row + column;
            uint64_t value = (uint64_t)a[row] * b[column] + product[index] + carry;
            product[index] = (uint32_t)value;
            carry = value >> 32;
        }
        product[row + 4] = (uint32_t)carry;
    }
    if ((product[4] | product[5] | product[6] | product[7]) != 0) {
        return false;
    }
    *result = (SignedMagnitude){join_limbs(product), left.negative != right.negative};
    return true;
}

static FpasBits divide(FpasBits numerator, FpasBits divisor, FpasBits *remainder)
{
    if (numerator.high == 0 && divisor.high == 0) {
        *remainder = (FpasBits){.low = numerator.low % divisor.low};
        return (FpasBits){.low = numerator.low / divisor.low};
    }

    FpasBits quotient = {0};
    FpasBits rest = {0};
    /* Each step extends the consumed numerator prefix by one bit. */
    for (unsigned int bit = 128; bit-- != 0;) {
        FpasBits place = power_of_two(bit);
        bool incoming = ((numerator.high & place.high) | (numerator.low & place.low)) != 0;
        rest.high = (rest.high << 1) | (rest.low >> 63);
        rest.low = (rest.low << 1) | (uint64_t)incoming;
        if (compare_bits(rest, divisor) >= 0) {
            rest = subtract_bits(rest, divisor);
            quotient.high |= place.high;
            quotient.low |= place.low;
        }
    }
    *remainder = rest;
    return quotient;
}

FpasIntegerStatus fpas_integer_operation(uint16_t opcode, const FpasIntegerType *type,
                                              FpasBits left, FpasBits right, FpasBits *result)
{
    switch (opcode) {
    case FPAS_OP_BIT_AND:
    case FPAS_OP_BIT_OR:
    case FPAS_OP_BIT_XOR:
    case FPAS_OP_BIT_NOT:
    case FPAS_OP_SHL:
    case FPAS_OP_SHR:
        return fpas_integer_bits(opcode, type, left, right, result);
    default:
        break;
    }

    SignedMagnitude a = unpack(type, left);
    SignedMagnitude b = unpack(type, right);
    SignedMagnitude value;

    switch (opcode) {
    case FPAS_OP_NEG:
        value = (SignedMagnitude){a.magnitude, !a.negative};
        break;
    case FPAS_OP_SUB:
        b.negative = !b.negative;
        /* fall through */
    case FPAS_OP_ADD:
        if (!sum(a, b, &value)) {
            return FPAS_INTEGER_OUT_OF_RANGE;
        }
        break;
    case FPAS_OP_MUL:
        if (!multiply(a, b, &value)) {
            return FPAS_INTEGER_OUT_OF_RANGE;
        }
        break;
    case FPAS_OP_IDIV:
    case FPAS_OP_MOD: {
        if (zero(b.magnitude)) {
            return FPAS_INTEGER_DIVIDE_BY_ZERO;
        }
        FpasBits remainder;
        FpasBits quotient = divide(a.magnitude, b.magnitude, &remainder);
        value = opcode == FPAS_OP_IDIV ?
                (SignedMagnitude){quotient, a.negative != b.negative} :
                (SignedMagnitude){remainder, a.negative};
        break;
    }
    default:
        return FPAS_INTEGER_OUT_OF_RANGE;
    }
    return pack(type, value, result) ? FPAS_INTEGER_OK : FPAS_INTEGER_OUT_OF_RANGE;
}

const char *fpas_integer_decimal(const FpasIntegerType *type, FpasBits value,
                                    char text[FPAS_INTEGER_TEXT_SIZE])
{
    SignedMagnitude number = unpack(type, value);
    uint32_t limbs[4];
    split_limbs(number.magnitude, limbs);
    char *digit = text + FPAS_INTEGER_TEXT_SIZE - 1;
    *digit = '\0';

    do {
        *--digit = (char)('0' + divide_limbs_small(limbs, 10));
    } while ((limbs[0] | limbs[1] | limbs[2] | limbs[3]) != 0);

    if (number.negative) {
        *--digit = '-';
    }
    return digit;
}
