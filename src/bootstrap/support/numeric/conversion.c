/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/rounding.h"
#include "numeric/integer.h"

#include <string.h>

enum {
    /* Local limbs for a converted coefficient before it needs heap storage. */
    LOCAL_LIMBS = 8,
    /* Largest decimal exponent that literal text may express for a nonzero value. */
    LITERAL_EXPONENT_LIMIT = 6500,
    /* Saturation bound for exponent digits in literal text. */
    EXPONENT_SATURATION = 1000000000,
    /* A safe hexadecimal digit bound for the largest supported numeric format. */
    MAX_HEX_DIGITS = FPAS_DECIMAL_MAX_EXPONENT + 34
};

typedef struct {
    /* Sign of the value, retained for zero. */
    bool negative;
    /* Unsigned coefficient. */
    FpasBig coefficient;
    /* Power of base that scales the coefficient. */
    int64_t exponent;
    /* Radix of exponent: 2 or 10. */
    unsigned int base;
    /* Local storage behind coefficient. */
    uint64_t local[LOCAL_LIMBS];
} Exact;

/* Limbs that hold a coefficient of coefficient_limbs scaled by base^exponent. */
static size_t scaled_limbs(size_t coefficient_limbs, unsigned int base, int64_t exponent)
{
    uint64_t magnitude = exponent < 0 ? (uint64_t)-exponent : (uint64_t)exponent;
    return coefficient_limbs + (size_t)(base == 10 ? magnitude / 16 : magnitude / 64) + 2;
}

/* Load the exact value of a valid number of type. Release value->coefficient afterward. */
static void exact_source(uint8_t type, FpasBits bits, Exact *value)
{
    *value = (Exact){.base = 10};
    value->coefficient = (FpasBig){value->local, 0, LOCAL_LIMBS, false};
    const FpasIntegerType *integer = fpas_integer_type(type);
    if (integer != NULL) {
        /* Sign-extend narrow signed values to 128 bits before taking the magnitude. */
        if (integer->is_signed && integer->width < 128 && ((bits.low >> (integer->width - 1)) & 1) != 0) {
            bits.high = UINT64_MAX;
            bits.low |= integer->width == 64 ? 0 : UINT64_MAX << integer->width;
        }
        value->negative = integer->is_signed && (bits.high >> 63) != 0;
        if (value->negative) {
            bits.low = ~bits.low + 1;
            bits.high = ~bits.high + (bits.low == 0);
        }
        (void)fpas_big_set(&value->coefficient, bits);
        return;
    }
    const FpasBinaryFormat *binary = fpas_binary_format(type);
    FpasScaledValue scaled = binary != NULL ? fpas_binary_unpack(binary, bits) : fpas_decimal_unpack(bits);
    value->negative = scaled.negative;
    value->exponent = scaled.exponent;
    value->base = binary != NULL ? 2 : 10;
    (void)fpas_big_set(&value->coefficient, scaled.coefficient);
}

/* Convert an exact integral value to integer type, or report a fraction or range failure. */
static FpasNumberStatus to_integer(Exact *value, const FpasIntegerType *target, FpasBits *out)
{
    FpasBig *magnitude = &value->coefficient;
    if (value->exponent > 0) {
        size_t bound = value->base == 10 ? 4 : 1;
        if ((uint64_t)value->exponent > 160 / bound || fpas_big_bits(magnitude) > 160 ||
            !fpas_big_multiply_power(magnitude, value->base, (size_t)value->exponent)) {
            return FPAS_NUMBER_OUT_OF_RANGE;
        }
    } else if (value->base == 2) {
        if (fpas_big_shift_right(magnitude, (size_t)-value->exponent)) {
            return FPAS_NUMBER_OUT_OF_RANGE;
        }
    } else {
        for (int64_t step = -value->exponent; step > 0; step -= 9) {
            uint64_t divisor = 1;
            for (int64_t digit = 0; digit < (step < 9 ? step : 9); ++digit) {
                divisor *= 10;
            }
            if (fpas_big_divide_small(magnitude, divisor) != 0) {
                return FPAS_NUMBER_OUT_OF_RANGE;
            }
        }
    }
    FpasBits bits;
    if (!fpas_big_bits_value(magnitude, &bits)) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    return fpas_integer_from_magnitude(target, bits, value->negative, out) ?
           FPAS_NUMBER_OK : FPAS_NUMBER_OUT_OF_RANGE;
}

/* Express value as numerator / denominator * base^exponent in the target base. */
static FpasNumberStatus rebase(const Exact *value, unsigned int base, FpasBig *numerator, FpasBig *denominator,
    uint64_t local[2][LOCAL_LIMBS], int64_t *exponent)
{
    bool fold = value->base != base && value->exponent != 0;
    size_t up = fold && value->exponent > 0 ? scaled_limbs(value->coefficient.count, value->base, value->exponent) :
                value->coefficient.count + 2;
    size_t down = fold && value->exponent < 0 ? scaled_limbs(0, value->base, value->exponent) : 2;
    bool opened = fpas_big_open(numerator, local[0], LOCAL_LIMBS, up);
    opened = fpas_big_open(denominator, local[1], LOCAL_LIMBS, down) && opened;
    if (!opened || !fpas_big_copy(numerator, &value->coefficient) || !fpas_big_set(denominator, (FpasBits){1, 0})) {
        return FPAS_NUMBER_MEMORY;
    }
    *exponent = fold ? 0 : value->exponent;
    if (fold && value->exponent > 0 &&
        !fpas_big_multiply_power(numerator, value->base, (size_t)value->exponent)) {
        return FPAS_NUMBER_MEMORY;
    }
    if (fold && value->exponent < 0 &&
        !fpas_big_multiply_power(denominator, value->base, (size_t)-value->exponent)) {
        return FPAS_NUMBER_MEMORY;
    }
    return FPAS_NUMBER_OK;
}

/* Round exact value to target. A nonzero value that rounds to zero is a range failure. */
static FpasNumberStatus convert_exact(Exact *value, uint8_t target, FpasBits *out)
{
    if (fpas_big_is_zero(&value->coefficient)) {
        return fpas_signed_zero(target, value->negative, out);
    }
    const FpasIntegerType *integer = fpas_integer_type(target);
    if (integer != NULL) {
        return to_integer(value, integer, out);
    }

    uint64_t local[2][LOCAL_LIMBS];
    FpasBig numerator, denominator;
    int64_t exponent = 0;
    const FpasBinaryFormat *binary = fpas_binary_format(target);
    FpasNumberStatus status = rebase(value, binary != NULL ? 2 : 10, &numerator, &denominator, local, &exponent);
    if (status == FPAS_NUMBER_OK) {
        status = binary != NULL ?
            fpas_round_binary(binary, value->negative, &numerator, &denominator, exponent, true, out) :
            fpas_round_decimal(value->negative, &numerator, &denominator, exponent, true, out);
    }
    fpas_big_close(&denominator);
    fpas_big_close(&numerator);
    return status;
}

FpasNumberStatus fpas_number_convert(uint8_t source, uint8_t target, FpasBits value, FpasBits *result)
{
    if (!fpas_is_number(source) || !fpas_is_number(target)) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    if (source == target) {
        *result = value;
        return FPAS_NUMBER_OK;
    }
    const FpasIntegerType *source_integer = fpas_integer_type(source);
    const FpasIntegerType *target_integer = fpas_integer_type(target);
    if (source_integer != NULL && target_integer != NULL) {
        return fpas_integer_convert(source_integer, target_integer, value, result) ?
               FPAS_NUMBER_OK : FPAS_NUMBER_OUT_OF_RANGE;
    }
    Exact exact;
    exact_source(source, value, &exact);
    return convert_exact(&exact, target, result);
}

static unsigned int hex_digit(unsigned char digit)
{
    if (digit >= '0' && digit <= '9') {
        return digit - '0';
    }
    if (digit >= 'a' && digit <= 'f') {
        return digit - 'a' + 10;
    }
    if (digit >= 'A' && digit <= 'F') {
        return digit - 'A' + 10;
    }
    return 16;
}

/* Parse hexadecimal digits after the sign and $ prefix into value. */
static FpasNumberStatus parse_hexadecimal(const char *text, Exact *value)
{
    if (*text == '\0') {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    while (*text == '0') {
        ++text;
    }
    size_t digits = strlen(text);
    if (digits > MAX_HEX_DIGITS) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    value->base = 2;
    if (!fpas_big_open(&value->coefficient, value->local, LOCAL_LIMBS, digits / 16 + 1)) {
        return FPAS_NUMBER_MEMORY;
    }
    for (; *text != '\0'; ++text) {
        unsigned int digit = hex_digit((unsigned char)*text);
        if (digit >= 16) {
            return FPAS_NUMBER_OUT_OF_RANGE;
        }
        if (!fpas_big_multiply_add(&value->coefficient, 16, digit)) {
            return FPAS_NUMBER_MEMORY;
        }
    }
    return FPAS_NUMBER_OK;
}

/* Parse signed decimal or hexadecimal literal text into value. */
static FpasNumberStatus parse_exact(const char *text, Exact *value)
{
    *value = (Exact){.base = 10};
    const char *cursor = text;
    if (*cursor == '+' || *cursor == '-') {
        value->negative = *cursor++ == '-';
    }
    if (*cursor == '$') {
        return parse_hexadecimal(cursor + 1, value);
    }
    size_t digits = 0, fraction = 0, significant = 0;
    bool point = false;
    const char *start = cursor;
    for (; (*cursor >= '0' && *cursor <= '9') || (*cursor == '.' && !point); ++cursor) {
        if (*cursor == '.') {
            point = true;
        } else {
            ++digits;
            fraction += point;
            significant += significant > 0 || *cursor != '0';
        }
    }
    if (digits == 0) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    const char *end = cursor;
    int64_t exponent = 0;
    if (*cursor == 'e' || *cursor == 'E') {
        bool negative = *++cursor == '-';
        cursor += *cursor == '+' || *cursor == '-';
        if (*cursor < '0' || *cursor > '9') {
            return FPAS_NUMBER_OUT_OF_RANGE;
        }
        for (; *cursor >= '0' && *cursor <= '9'; ++cursor) {
            exponent = exponent >= EXPONENT_SATURATION ? exponent : exponent * 10 + (*cursor - '0');
        }
        exponent = negative ? -exponent : exponent;
    }
    if (*cursor != '\0' || digits > SIZE_MAX / 4) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    if (significant == 0) {
        return FPAS_NUMBER_OK;
    }
    value->exponent = exponent - (int64_t)fraction;
    int64_t adjusted = value->exponent + (int64_t)significant - 1;
    if (adjusted < -LITERAL_EXPONENT_LIMIT || adjusted > LITERAL_EXPONENT_LIMIT) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }

    if (!fpas_big_open(&value->coefficient, value->local, LOCAL_LIMBS, significant / 16 + 2)) {
        return FPAS_NUMBER_MEMORY;
    }
    uint64_t chunk = 0, scale = 1;
    for (const char *digit = start; digit < end; ++digit) {
        if (*digit == '.') {
            continue;
        }
        chunk = chunk * 10 + (uint64_t)(*digit - '0');
        scale *= 10;
        if (scale == UINT64_C(10000000000000000000) &&
            !fpas_big_multiply_add(&value->coefficient, scale, chunk)) {
            return FPAS_NUMBER_MEMORY;
        }
        if (scale == UINT64_C(10000000000000000000)) {
            chunk = 0;
            scale = 1;
        }
    }
    if (scale > 1 && !fpas_big_multiply_add(&value->coefficient, scale, chunk)) {
        return FPAS_NUMBER_MEMORY;
    }
    return FPAS_NUMBER_OK;
}

FpasNumberStatus fpas_number_parse(uint8_t type, const char *text, FpasBits *result)
{
    if (!fpas_is_number(type)) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    Exact value;
    FpasNumberStatus status = parse_exact(text, &value);
    if (status == FPAS_NUMBER_OK) {
        status = convert_exact(&value, type, result);
    }
    fpas_big_close(&value.coefficient);
    return status;
}
