/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/rounding.h"
#include "numeric/integer.h"

enum {
    /* Local limbs for intermediate values of ordinary arithmetic. */
    LOCAL_LIMBS = 24,
    /* Limbs for a rounded quotient and its powers: at most 10^42 or 2^140. */
    SMALL_LIMBS = 4,
    /* Headroom above the larger operand for scaled quotients. */
    HEADROOM_LIMBS = 6
};

/* Return floor(n * log10(2)) or one less for positive n, or one more for negative n. */
static int64_t floor_log10_pow2(int64_t n)
{
    /* 1292913986 / 2^32 is slightly below log10(2); |n| stays far below 2^31. */
    int64_t product = n * INT64_C(1292913986);
    const int64_t scale = INT64_C(1) << 32;
    return product >= 0 ? product / scale : -((-product + scale - 1) / scale);
}

static size_t digit_count(const FpasBig *value, unsigned int base)
{
    if (base == 2) {
        return fpas_big_bits(value);
    }
    uint64_t storage[SMALL_LIMBS];
    FpasBig copy = {storage, 0, SMALL_LIMBS, false};
    if (!fpas_big_copy(&copy, value)) {
        return SIZE_MAX;
    }
    size_t digits = 0;
    while (copy.count > 1 || (copy.count == 1 && copy.limb[0] >= 1000000000)) {
        (void)fpas_big_divide_small(&copy, 1000000000);
        digits += 9;
    }
    for (uint64_t rest = copy.count ? copy.limb[0] : 0; rest != 0; rest /= 10) {
        ++digits;
    }
    return digits;
}

static bool power(FpasBig *out, unsigned int base, size_t exponent)
{
    return fpas_big_set(out, (FpasBits){1, 0}) && fpas_big_multiply_power(out, base, exponent);
}

/* Divide value by base^count, truncating. Return whether a nonzero remainder was discarded. */
static bool drop_digits(FpasBig *value, unsigned int base, size_t count)
{
    if (base == 2) {
        return fpas_big_shift_right(value, count);
    }
    static const uint64_t powers[] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000};
    bool sticky = false;
    while (count > 0 && value->count > 0) {
        size_t step = count < 9 ? count : 9;
        sticky = fpas_big_divide_small(value, powers[step]) != 0 || sticky;
        count -= step;
    }
    return sticky;
}

static bool is_one(const FpasBig *value)
{
    return value->count == 1 && value->limb[0] == 1;
}

/* Compute the truncated quotient of numerator / (denominator * base^shift) in quotient and report
 * whether a remainder was discarded in sticky. */
static FpasNumberStatus scaled_quotient(const FpasRounding *rule, const FpasBig *numerator,
    const FpasBig *denominator, int64_t shift, FpasBig *quotient, bool *sticky)
{
    size_t larger = numerator->count > denominator->count ? numerator->count : denominator->count;
    size_t capacity = larger + HEADROOM_LIMBS;
    uint64_t local[2][LOCAL_LIMBS];
    FpasBig scaled, divisor;
    bool opened = fpas_big_open(&scaled, local[0], LOCAL_LIMBS, capacity);
    opened = fpas_big_open(&divisor, local[1], LOCAL_LIMBS, capacity) && opened;
    bool done = opened && fpas_big_copy(&scaled, numerator) && fpas_big_copy(&divisor, denominator);
    *sticky = false;
    if (done && is_one(denominator)) {
        /* An integer numerator only needs scaling by a power of the radix. */
        if (shift < 0) {
            done = fpas_big_multiply_power(&scaled, rule->base, (size_t)-shift);
        } else {
            *sticky = drop_digits(&scaled, rule->base, (size_t)shift);
        }
        done = done && fpas_big_copy(quotient, &scaled);
    } else if (done) {
        done = shift < 0 ? fpas_big_multiply_power(&scaled, rule->base, (size_t)-shift) :
                           fpas_big_multiply_power(&divisor, rule->base, (size_t)shift);
        done = done && fpas_big_divide(&scaled, &divisor, quotient);
        *sticky = done && !fpas_big_is_zero(&scaled);
    }
    fpas_big_close(&divisor);
    fpas_big_close(&scaled);
    return done ? FPAS_NUMBER_OK : FPAS_NUMBER_MEMORY;
}

/* Round quotient, which has a guard digit below base^drop, and store the result in out. */
static FpasNumberStatus round_digits(const FpasRounding *rule, FpasBig *quotient, bool sticky, size_t drop,
    FpasRounded *out, int64_t *exponent)
{
    sticky = drop_digits(quotient, rule->base, drop - 1) || sticky;
    uint64_t guard = rule->base == 2 ? (quotient->count > 0 ? quotient->limb[0] & 1 : 0) :
                     fpas_big_divide_small(quotient, 10);
    if (rule->base == 2) {
        (void)fpas_big_shift_right(quotient, 1);
    }
    uint64_t half = rule->base / 2;
    bool odd = quotient->count > 0 && (quotient->limb[0] & 1) != 0;
    if (guard > half || (guard == half && (sticky || odd))) {
        if (!fpas_big_multiply_add(quotient, 1, 1)) {
            return FPAS_NUMBER_MEMORY;
        }
        /* Carry into a new leading digit leaves base^precision, which is base^(precision - 1) one digit up. */
        uint64_t storage[SMALL_LIMBS];
        FpasBig limit = {storage, 0, SMALL_LIMBS, false};
        if (!power(&limit, rule->base, rule->precision)) {
            return FPAS_NUMBER_MEMORY;
        }
        if (fpas_big_compare(quotient, &limit) == 0) {
            (void)drop_digits(quotient, rule->base, 1);
            ++*exponent;
        }
    }
    return fpas_big_bits_value(quotient, &out->coefficient) ? FPAS_NUMBER_OK : FPAS_NUMBER_MEMORY;
}

FpasNumberStatus fpas_round(const FpasRounding *rule, const FpasBig *numerator, const FpasBig *denominator,
    int64_t exponent, FpasRounded *out)
{
    *out = (FpasRounded){{0, 0}, 0};
    if (fpas_big_is_zero(numerator)) {
        return FPAS_NUMBER_OK;
    }
    if (is_one(denominator) && numerator->count <= 2 && exponent >= rule->min_exponent &&
        digit_count(numerator, rule->base) <= rule->precision) {
        /* The value is exact. Normalize a binary coefficient to the full precision where possible. */
        FpasBits exact;
        (void)fpas_big_bits_value(numerator, &exact);
        if (rule->base == 2) {
            uint64_t storage[SMALL_LIMBS];
            FpasBig normal = {storage, 0, SMALL_LIMBS, false};
            int64_t room = (int64_t)rule->precision - (int64_t)fpas_big_bits(numerator);
            int64_t slack = exponent - rule->min_exponent;
            int64_t shift = room < slack ? room : slack;
            (void)fpas_big_copy(&normal, numerator);
            (void)fpas_big_shift_left(&normal, (size_t)shift);
            (void)fpas_big_bits_value(&normal, &exact);
            exponent -= shift;
        }
        *out = (FpasRounded){exact, exponent};
        return FPAS_NUMBER_OK;
    }

    /* Choose shift so that the quotient keeps at least one guard digit below the precision. */
    int64_t length = (int64_t)fpas_big_bits(numerator) - (int64_t)fpas_big_bits(denominator);
    int64_t estimate = rule->base == 2 ? length - 1 : floor_log10_pow2(length - 1);
    int64_t shift = estimate - (int64_t)rule->precision - (rule->base == 2 ? 2 : 1);
    int64_t lowest = rule->min_exponent - exponent - 1;
    if (shift < lowest) {
        shift = lowest;
        int64_t upper = rule->base == 2 ? length + 1 : estimate + 3;
        if (upper <= shift - 1) {
            return FPAS_NUMBER_OK;
        }
    }

    uint64_t storage[SMALL_LIMBS];
    FpasBig quotient = {storage, 0, SMALL_LIMBS, false};
    bool sticky = false;
    size_t digits = 0;
    int64_t drop = 0;
    for (int attempt = 0; attempt < 4; ++attempt) {
        FpasNumberStatus status = scaled_quotient(rule, numerator, denominator, shift, &quotient, &sticky);
        if (status != FPAS_NUMBER_OK) {
            return status;
        }
        digits = digit_count(&quotient, rule->base);
        drop = (int64_t)digits - (int64_t)rule->precision;
        if (rule->min_exponent - exponent - shift > drop) {
            drop = rule->min_exponent - exponent - shift;
        }
        if (drop >= 1) {
            break;
        }
        shift -= 2;
    }
    if (drop < 1 || digits == SIZE_MAX) {
        return FPAS_NUMBER_MEMORY;
    }
    if ((uint64_t)drop > digits + 1) {
        return FPAS_NUMBER_OK;
    }

    int64_t scale = exponent + shift + drop;
    FpasNumberStatus status = round_digits(rule, &quotient, sticky, (size_t)drop, out, &scale);
    out->exponent = scale;
    return status;
}

FpasNumberStatus fpas_signed_zero(uint8_t type, bool negative, FpasBits *out)
{
    const FpasBinaryFormat *binary = fpas_binary_format(type);
    if (binary != NULL) {
        *out = fpas_binary_pack(binary, 0, (FpasBits){0, 0}, negative);
        return FPAS_NUMBER_OK;
    }
    if (type == FPAS_TYPE_DECIMAL) {
        return fpas_decimal_pack((FpasScaledValue){{0, 0}, 0, negative}, out) ?
               FPAS_NUMBER_OK : FPAS_NUMBER_OUT_OF_RANGE;
    }
    const FpasIntegerType *integer = fpas_integer_type(type);
    return integer != NULL && fpas_integer_from_magnitude(integer, (FpasBits){0, 0}, negative, out) ?
           FPAS_NUMBER_OK : FPAS_NUMBER_OUT_OF_RANGE;
}

static bool is_zero_bits(FpasBits bits)
{
    return (bits.low | bits.high) == 0;
}

FpasNumberStatus fpas_round_binary(const FpasBinaryFormat *format, bool negative, const FpasBig *numerator,
    const FpasBig *denominator, int64_t exponent, bool zero_is_error, FpasBits *out)
{
    const FpasRounding rule = {2, format->fraction + 1, 1 - format->bias - (int64_t)format->fraction};
    FpasRounded rounded;
    FpasNumberStatus status = fpas_round(&rule, numerator, denominator, exponent, &rounded);
    if (status != FPAS_NUMBER_OK) {
        return status;
    }
    if (is_zero_bits(rounded.coefficient)) {
        if (zero_is_error) {
            return FPAS_NUMBER_OUT_OF_RANGE;
        }
        *out = fpas_binary_pack(format, 0, rounded.coefficient, negative);
        return FPAS_NUMBER_OK;
    }

    unsigned int top = format->fraction >= 64 ? format->fraction - 64 : format->fraction;
    uint64_t leading = format->fraction >= 64 ? rounded.coefficient.high : rounded.coefficient.low;
    bool normal = (leading >> top) != 0;
    int64_t field = normal ? rounded.exponent + (int64_t)format->fraction + format->bias : 0;
    if (field > 2 * (int64_t)format->bias) {
        return FPAS_NUMBER_OUT_OF_RANGE;
    }
    *out = fpas_binary_pack(format, (unsigned int)field, rounded.coefficient, negative);
    return FPAS_NUMBER_OK;
}

FpasNumberStatus fpas_round_decimal(bool negative, const FpasBig *numerator, const FpasBig *denominator,
    int64_t exponent, bool zero_is_error, FpasBits *out)
{
    const FpasRounding rule = {10, 34, FPAS_DECIMAL_MIN_EXPONENT};
    FpasRounded rounded;
    FpasNumberStatus status = fpas_round(&rule, numerator, denominator, exponent, &rounded);
    if (status != FPAS_NUMBER_OK) {
        return status;
    }
    if (is_zero_bits(rounded.coefficient)) {
        return zero_is_error ? FPAS_NUMBER_OUT_OF_RANGE : fpas_signed_zero(FPAS_TYPE_DECIMAL, negative, out);
    }
    if (rounded.exponent > FPAS_DECIMAL_MAX_EXPONENT) {
        /* An exact short coefficient above the exponent range gains zeros while it keeps 34 digits. */
        uint64_t storage[2][SMALL_LIMBS];
        FpasBig coefficient = {storage[0], 0, SMALL_LIMBS, false};
        FpasBig limit = {storage[1], 0, SMALL_LIMBS, false};
        int64_t excess = rounded.exponent - FPAS_DECIMAL_MAX_EXPONENT;
        if (excess >= (int64_t)rule.precision || !fpas_big_set(&coefficient, rounded.coefficient) ||
            !fpas_big_multiply_power(&coefficient, 10, (size_t)excess) || !power(&limit, 10, rule.precision) ||
            fpas_big_compare(&coefficient, &limit) >= 0) {
            return FPAS_NUMBER_OUT_OF_RANGE;
        }
        (void)fpas_big_bits_value(&coefficient, &rounded.coefficient);
        rounded.exponent = FPAS_DECIMAL_MAX_EXPONENT;
    }

    FpasScaledValue value = {rounded.coefficient, (int)rounded.exponent, negative};
    while (value.exponent < FPAS_DECIMAL_MAX_EXPONENT) {
        FpasBits next = value.coefficient;
        if (fpas_uint128_divide_small(&next, 10) != 0) {
            break;
        }
        value.coefficient = next;
        ++value.exponent;
    }
    return fpas_decimal_pack(value, out) ? FPAS_NUMBER_OK : FPAS_NUMBER_OUT_OF_RANGE;
}
