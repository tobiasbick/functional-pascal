/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/bignum.h"

#include <stdlib.h>
#include <string.h>

static void normalize(FpasBig *value)
{
    while (value->count > 0 && value->limb[value->count - 1] == 0) {
        --value->count;
    }
}

/* Return the low word of left * right and store the high word in high. */
static uint64_t multiply_word(uint64_t left, uint64_t right, uint64_t *high)
{
    uint64_t l0 = (uint32_t)left, l1 = left >> 32, r0 = (uint32_t)right, r1 = right >> 32;
    uint64_t p00 = l0 * r0, p01 = l0 * r1, p10 = l1 * r0, p11 = l1 * r1;
    uint64_t middle = (p00 >> 32) + (uint32_t)p01 + (uint32_t)p10;
    *high = p11 + (p01 >> 32) + (p10 >> 32) + (middle >> 32);
    return (middle << 32) | (uint32_t)p00;
}

bool fpas_big_open(FpasBig *out, uint64_t *local, size_t local_capacity, size_t needed)
{
    *out = (FpasBig){local, 0, local_capacity, false};
    if (needed <= local_capacity) {
        return true;
    }
    if (needed > SIZE_MAX / sizeof(uint64_t)) {
        return false;
    }
    uint64_t *storage = malloc(needed * sizeof(uint64_t));
    if (storage == NULL) {
        return false;
    }
    *out = (FpasBig){storage, 0, needed, true};
    return true;
}

void fpas_big_close(FpasBig *value)
{
    if (value->owned) {
        free(value->limb);
    }
    *value = (FpasBig){NULL, 0, 0, false};
}

bool fpas_big_set(FpasBig *out, FpasBits value)
{
    if (out->capacity < 2) {
        return false;
    }
    out->limb[0] = value.low;
    out->limb[1] = value.high;
    out->count = 2;
    normalize(out);
    return true;
}

bool fpas_big_copy(FpasBig *out, const FpasBig *source)
{
    if (source->count > out->capacity) {
        return false;
    }
    if (source->count > 0) {
        memmove(out->limb, source->limb, source->count * sizeof(uint64_t));
    }
    out->count = source->count;
    return true;
}

bool fpas_big_bits_value(const FpasBig *value, FpasBits *out)
{
    if (value->count > 2) {
        return false;
    }
    *out = (FpasBits){value->count > 0 ? value->limb[0] : 0, value->count > 1 ? value->limb[1] : 0};
    return true;
}

bool fpas_big_is_zero(const FpasBig *value)
{
    return value->count == 0;
}

size_t fpas_big_bits(const FpasBig *value)
{
    if (value->count == 0) {
        return 0;
    }
    uint64_t top = value->limb[value->count - 1];
    size_t width = 0;
    while (top != 0) {
        ++width;
        top >>= 1;
    }
    return (value->count - 1) * 64 + width;
}

int fpas_big_compare(const FpasBig *left, const FpasBig *right)
{
    if (left->count != right->count) {
        return left->count < right->count ? -1 : 1;
    }
    for (size_t index = left->count; index-- > 0;) {
        if (left->limb[index] != right->limb[index]) {
            return left->limb[index] < right->limb[index] ? -1 : 1;
        }
    }
    return 0;
}

bool fpas_big_shift_left(FpasBig *value, size_t bits)
{
    if (value->count == 0 || bits == 0) {
        return true;
    }
    size_t words = bits / 64;
    unsigned int rest = (unsigned int)(bits % 64);
    if (words > value->capacity || value->count > value->capacity - words) {
        return false;
    }
    size_t count = value->count + words;
    uint64_t carry = rest == 0 ? 0 : value->limb[value->count - 1] >> (64 - rest);
    if (carry != 0 && count == value->capacity) {
        return false;
    }
    for (size_t index = value->count; index-- > 0;) {
        uint64_t lower = rest == 0 || index == 0 ? 0 : value->limb[index - 1] >> (64 - rest);
        value->limb[index + words] = (value->limb[index] << rest) | lower;
    }
    memset(value->limb, 0, words * sizeof(uint64_t));
    if (carry != 0) {
        value->limb[count++] = carry;
    }
    value->count = count;
    return true;
}

bool fpas_big_shift_right(FpasBig *value, size_t bits)
{
    if (bits == 0 || value->count == 0) {
        return false;
    }
    size_t words = bits / 64;
    unsigned int rest = (unsigned int)(bits % 64);
    if (words >= value->count) {
        value->count = 0;
        return true;
    }
    bool sticky = false;
    for (size_t index = 0; index < words; ++index) {
        sticky = sticky || value->limb[index] != 0;
    }
    if (rest != 0) {
        sticky = sticky || (value->limb[words] & ((UINT64_C(1) << rest) - 1)) != 0;
    }
    size_t count = value->count - words;
    for (size_t index = 0; index < count; ++index) {
        uint64_t upper = rest == 0 || index + words + 1 >= value->count ? 0 :
                         value->limb[index + words + 1] << (64 - rest);
        value->limb[index] = (value->limb[index + words] >> rest) | upper;
    }
    value->count = count;
    normalize(value);
    return sticky;
}

bool fpas_big_multiply_add(FpasBig *value, uint64_t factor, uint64_t addend)
{
    uint64_t carry = addend;
    for (size_t index = 0; index < value->count; ++index) {
        uint64_t high;
        uint64_t low = multiply_word(value->limb[index], factor, &high);
        low += carry;
        carry = high + (low < carry);
        value->limb[index] = low;
    }
    if (carry != 0) {
        if (value->count == value->capacity) {
            return false;
        }
        value->limb[value->count++] = carry;
    }
    normalize(value);
    return true;
}

bool fpas_big_multiply_power(FpasBig *value, unsigned int base, size_t exponent)
{
    if (base == 2) {
        return fpas_big_shift_left(value, exponent);
    }
    const uint64_t chunk = UINT64_C(10000000000000000000);
    while (exponent >= 19) {
        if (!fpas_big_multiply_add(value, chunk, 0)) {
            return false;
        }
        exponent -= 19;
    }
    uint64_t factor = 1;
    while (exponent-- > 0) {
        factor *= 10;
    }
    return fpas_big_multiply_add(value, factor, 0);
}

bool fpas_big_multiply(FpasBig *out, const FpasBig *left, const FpasBig *right)
{
    out->count = 0;
    if (left->count == 0 || right->count == 0) {
        return true;
    }
    if (left->count > out->capacity || right->count > out->capacity - left->count) {
        return false;
    }
    size_t count = left->count + right->count;
    memset(out->limb, 0, count * sizeof(uint64_t));
    for (size_t i = 0; i < left->count; ++i) {
        uint64_t carry = 0;
        for (size_t j = 0; j < right->count; ++j) {
            uint64_t high;
            uint64_t low = multiply_word(left->limb[i], right->limb[j], &high);
            low += carry;
            high += low < carry;
            out->limb[i + j] += low;
            carry = high + (out->limb[i + j] < low);
        }
        out->limb[i + right->count] = carry;
    }
    out->count = count;
    normalize(out);
    return true;
}

bool fpas_big_add(FpasBig *value, const FpasBig *addend)
{
    size_t count = value->count > addend->count ? value->count : addend->count;
    if (count > value->capacity) {
        return false;
    }
    for (size_t index = value->count; index < count; ++index) {
        value->limb[index] = 0;
    }
    uint64_t carry = 0;
    for (size_t index = 0; index < count; ++index) {
        uint64_t other = index < addend->count ? addend->limb[index] : 0;
        uint64_t sum = value->limb[index] + other;
        uint64_t next = sum < other;
        value->limb[index] = sum + carry;
        carry = next + (value->limb[index] < sum);
    }
    if (carry != 0) {
        if (count == value->capacity) {
            return false;
        }
        value->limb[count++] = carry;
    }
    value->count = count;
    return true;
}

void fpas_big_subtract(FpasBig *value, const FpasBig *subtrahend)
{
    uint64_t borrow = 0;
    for (size_t index = 0; index < value->count; ++index) {
        uint64_t other = index < subtrahend->count ? subtrahend->limb[index] : 0;
        uint64_t current = value->limb[index];
        uint64_t difference = current - other;
        uint64_t next = current < other;
        value->limb[index] = difference - borrow;
        borrow = next + (difference < borrow);
    }
    normalize(value);
}

uint64_t fpas_big_divide_small(FpasBig *value, uint64_t divisor)
{
    uint64_t remainder = 0;
    for (size_t index = value->count; index-- > 0;) {
        uint64_t word = value->limb[index];
        uint64_t upper = (remainder << 32) | (word >> 32);
        uint64_t high = upper / divisor;
        remainder = upper % divisor;
        uint64_t lower = (remainder << 32) | (uint32_t)word;
        value->limb[index] = (high << 32) | (lower / divisor);
        remainder = lower % divisor;
    }
    normalize(value);
    return remainder;
}

/* Split count limbs of value into 32-bit digits shifted left by shift bits. Write count * 2 + 1 digits. */
static void split_digits(uint32_t *out, const uint64_t *value, size_t count, unsigned int shift)
{
    uint32_t carry = 0;
    for (size_t index = 0; index < count * 2; ++index) {
        uint32_t digit = (uint32_t)(value[index / 2] >> (32 * (index % 2)));
        out[index] = (digit << shift) | carry;
        carry = shift == 0 ? 0 : digit >> (32 - shift);
    }
    out[count * 2] = carry;
}

/* Divide the normalized digits u[0 .. m + n] by v[0 .. n - 1], n >= 2, with Knuth's algorithm D.
 * Store m + 1 quotient digits in q and leave the remainder in u[0 .. n - 1]. */
static void divide_digits(uint32_t *q, uint32_t *u, const uint32_t *v, size_t m, size_t n)
{
    const uint64_t base = UINT64_C(1) << 32;
    for (size_t j = m + 1; j-- > 0;) {
        uint64_t top = ((uint64_t)u[j + n] << 32) | u[j + n - 1];
        uint64_t estimate = top / v[n - 1];
        uint64_t rest = top % v[n - 1];
        while (estimate >= base || estimate * v[n - 2] > ((rest << 32) | u[j + n - 2])) {
            --estimate;
            rest += v[n - 1];
            if (rest >= base) {
                break;
            }
        }
        uint64_t borrow = 0;
        for (size_t i = 0; i < n; ++i) {
            uint64_t product = estimate * v[i] + borrow;
            uint32_t low = (uint32_t)product;
            borrow = (product >> 32) + (u[i + j] < low);
            u[i + j] -= low;
        }
        bool negative = u[j + n] < borrow;
        u[j + n] -= (uint32_t)borrow;
        if (negative) {
            --estimate;
            uint64_t carry = 0;
            for (size_t i = 0; i < n; ++i) {
                uint64_t sum = (uint64_t)u[i + j] + v[i] + carry;
                u[i + j] = (uint32_t)sum;
                carry = sum >> 32;
            }
            u[j + n] += (uint32_t)carry;
        }
        q[j] = (uint32_t)estimate;
    }
}

static unsigned int leading_zeros(uint32_t digit)
{
    unsigned int count = 0;
    for (uint32_t mask = UINT32_C(1) << 31; mask != 0 && (digit & mask) == 0; mask >>= 1) {
        ++count;
    }
    return count;
}

bool fpas_big_divide(FpasBig *numerator, const FpasBig *divisor, FpasBig *quotient)
{
    quotient->count = 0;
    if (divisor->count == 0) {
        return false;
    }
    if (fpas_big_compare(numerator, divisor) < 0) {
        return true;
    }
    if (divisor->count == 1 && divisor->limb[0] <= (UINT64_C(1) << 32)) {
        FpasBig working = *numerator;
        uint64_t local[8];
        bool temporary = false;
        if (numerator->count > quotient->capacity) {
            /* The quotient can shrink. Divide a copy so a rejected result leaves numerator intact. */
            if (!fpas_big_open(&working, local, sizeof local / sizeof local[0], numerator->count) ||
                !fpas_big_copy(&working, numerator)) {
                fpas_big_close(&working);
                return false;
            }
            temporary = true;
        }
        uint64_t remainder = fpas_big_divide_small(&working, divisor->limb[0]);
        bool stored = fpas_big_copy(quotient, &working);
        if (temporary)
            fpas_big_close(&working);
        if (!stored)
            return false;
        numerator->limb[0] = remainder;
        numerator->count = remainder != 0;
        return true;
    }

    /* Work on 32-bit digits so that each estimate needs only a 64-bit division. */
    size_t n = divisor->count * 2 - ((uint32_t)(divisor->limb[divisor->count - 1] >> 32) == 0);
    size_t total = numerator->count * 2 + 1;
    size_t m = total - 1 - n;
    if (total > SIZE_MAX / sizeof(uint32_t) / 3) {
        return false;
    }
    uint32_t local[96];
    size_t needed = total * 2 + divisor->count * 2 + 1;
    uint32_t *digits = needed <= sizeof local / sizeof local[0] ? local : malloc(needed * sizeof(uint32_t));
    if (digits == NULL) {
        return false;
    }
    uint32_t *u = digits, *v = digits + total, *q = v + divisor->count * 2 + 1;
    split_digits(v, divisor->limb, divisor->count, 0);
    unsigned int shift = leading_zeros(v[n - 1]);
    split_digits(v, divisor->limb, divisor->count, shift);
    split_digits(u, numerator->limb, numerator->count, shift);
    divide_digits(q, u, v, m, n);

    size_t quotient_digits = m + 1;
    while (quotient_digits > 0 && q[quotient_digits - 1] == 0)
        --quotient_digits;
    size_t quotient_limbs = (quotient_digits + 1) / 2;
    if (quotient_limbs > quotient->capacity) {
        if (digits != local)
            free(digits);
        return false;
    }

    memset(quotient->limb, 0, quotient_limbs * sizeof(uint64_t));
    for (size_t index = 0; index < quotient_digits; ++index) {
        quotient->limb[index / 2] |= (uint64_t)q[index] << (32 * (index % 2));
    }
    quotient->count = quotient_limbs;
    for (size_t index = 0; index < numerator->count; ++index) {
        numerator->limb[index] = 0;
    }
    for (size_t index = 0; index < n; ++index) {
        uint32_t digit = (u[index] >> shift) | (shift == 0 || index + 1 >= n ? 0 : u[index + 1] << (32 - shift));
        numerator->limb[index / 2] |= (uint64_t)digit << (32 * (index % 2));
    }
    normalize(numerator);
    if (digits != local) {
        free(digits);
    }
    return true;
}
