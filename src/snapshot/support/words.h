/* [Documentation](../../../docs/pascal/program-structure/build/snapshot.md) */

#ifndef FPAS_SNAPSHOT_WORDS_H
#define FPAS_SNAPSHOT_WORDS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <limits.h>

_Static_assert(CHAR_BIT == 8 && sizeof(uint32_t) == 4 && sizeof(uint64_t) == 8 && sizeof(void *) == 8,
               "The FPAS bootstrap requires eight-bit bytes and 64-bit pointers.");
#ifdef _WIN32
#define SOURCE_ENVIRONMENT ((uintptr_t)0)
#if defined(_MSC_VER) && defined(_M_X64)
unsigned __int64 __readgsqword(unsigned long offset);
#pragma intrinsic(__readgsqword)
#define SOURCE_CURRENT_FIBER ((uintptr_t)__readgsqword(0x20))
#define SOURCE_UNREACHABLE() __assume(0)
unsigned int _mm_getcsr(void);
#pragma intrinsic(_mm_getcsr)
#define SOURCE_MXCSR _mm_getcsr()
#else
#error The bundled Windows runtime requires the MSVC x64 intrinsics.
#endif
#elif (defined(__linux__) && defined(__x86_64__) && defined(__GLIBC__)) || \
    (defined(__FreeBSD__) && defined(__x86_64__))
extern char **environ;
#define SOURCE_ENVIRONMENT ((uintptr_t)environ)
#define SOURCE_MXCSR __builtin_ia32_stmxcsr()
#define SOURCE_UNREACHABLE() __builtin_unreachable()
#else
#error "The bootstrap runtime requires native environment and CPU operations for this target"
#endif

#if defined(__GNUC__) || defined(__clang__)
#define source_memcpy __builtin_memcpy
#define source_memmove __builtin_memmove
#define source_memset __builtin_memset
#else
void *memcpy(void *destination, const void *source, size_t count);
void *memmove(void *destination, const void *source, size_t count);
void *memset(void *destination, int value, size_t count);
#define source_memcpy memcpy
#define source_memmove memmove
#define source_memset memset
#endif

/* The generated runtime reports the fatal error and terminates the process. */
static inline void source_fail(void)
{
    fpn_raw_fail();
    SOURCE_UNREACHABLE();
}

static inline uint64_t source_mask(unsigned width)
{
    return UINT64_MAX >> (64u - width);
}

static inline uint64_t source_normalize(uint64_t value, unsigned width, bool sign)
{
    const uint64_t mask = source_mask(width);
    const uint64_t high = UINT64_C(1) << (width - 1u);
    return sign && (value & high) ? value | ~mask : value & mask;
}

static inline uint64_t source_checked(uint64_t value, unsigned width, bool sign)
{
    if (source_normalize(value, width, sign) != value)
        source_fail();
    return value;
}

static inline uint64_t source_convert(uint64_t value, unsigned width, bool source_sign, bool target_sign)
{
    if (source_sign != target_sign && (value >> 63))
        source_fail();
    return source_checked(value, width, target_sign);
}

static inline uint64_t source_add(uint64_t left, uint64_t right, unsigned width, bool sign)
{
    uint64_t result = left + right;
    if (sign ? ((~(left ^ right) & (left ^ result)) >> 63) != 0 : result < left)
        source_fail();
    return source_checked(result, width, sign);
}

static inline uint64_t source_sub(uint64_t left, uint64_t right, unsigned width, bool sign)
{
    uint64_t result = left - right;
    if (sign ? (((left ^ right) & (left ^ result)) >> 63) != 0 : left < right)
        source_fail();
    return source_checked(result, width, sign);
}

static inline uint64_t source_mul(uint64_t left, uint64_t right, unsigned width, bool sign)
{
    bool left_negative = sign && (left >> 63);
    bool right_negative = sign && (right >> 63);
    bool negative = left_negative != right_negative;
    uint64_t a = left_negative ? UINT64_C(0) - left : left;
    uint64_t b = right_negative ? UINT64_C(0) - right : right;
    uint64_t limit = sign ? (uint64_t)INT64_MAX + negative : UINT64_MAX;
    if (a && b > limit / a)
        source_fail();
    uint64_t bits = a * b;
    return source_checked(negative ? UINT64_C(0) - bits : bits, width, sign);
}

static inline uint64_t source_division(uint64_t left, uint64_t right, unsigned width, bool sign, bool remainder)
{
    if (!right)
        source_fail();
    if (sign) {
        if (left == (UINT64_C(1) << 63) && right == UINT64_MAX) {
            if (remainder)
                return 0;
            source_fail();
        }
        int64_t a, b;
        source_memcpy(&a, &left, sizeof(a));
        source_memcpy(&b, &right, sizeof(b));
        return source_checked((uint64_t)(remainder ? a % b : a / b), width, true);
    }
    return remainder ? left % right : left / right;
}

static inline uint64_t source_shift(uint64_t value, uint64_t count, unsigned width, bool sign, bool right)
{
    if (count >= width)
        source_fail();
    uint64_t bits = right ? (value & source_mask(width)) >> count : value << count;
    return source_normalize(bits, width, sign);
}

static inline bool in_mask(uint64_t value, uint64_t first, uint64_t mask)
{
    uint64_t distance = value - first;
    return distance < 64 && ((mask >> distance) & 1);
}

/* Use unsigned arithmetic for wrapped products. The unsigned product's high
   word needs one correction for each negative signed operand. */
static inline uint64_t mul_high(uint64_t a, uint64_t b, unsigned width, bool sign)
{
    unsigned half = width / 2;
    uint64_t mask = source_mask(half);
    uint64_t al = a & mask, ah = (a >> half) & mask;
    uint64_t bl = b & mask, bh = (b >> half) & mask;
    uint64_t cross = ah * bl + ((al * bl) >> half);
    uint64_t high = ah * bh + (cross >> half) + (((cross & mask) + al * bh) >> half);
    if (sign && (a >> 63)) high -= b;
    if (sign && (b >> 63)) high -= a;
    return source_normalize(high, width, sign);
}

static inline uint64_t rotate(uint64_t value, uint64_t count, unsigned width, bool sign, bool right)
{
    unsigned n = (unsigned)(right ? 0 - count : count) & (width - 1);
    value &= source_mask(width);
    if (n) value = (value << n) | (value >> (width - n));
    return source_normalize(value, width, sign);
}

static inline uint64_t word_shift(uint64_t a, uint64_t count, unsigned width, bool sign,
                                  bool right, bool arithmetic)
{
    unsigned n = (unsigned)count & (width - 1);
    if (!right) return source_normalize(a << n, width, sign);
    uint64_t bits = (a & source_mask(width)) >> n;
    if (arithmetic && (a >> 63)) bits |= ~source_mask(width - n);
    return source_normalize(bits, width, sign);
}

static inline uint64_t permute(uint64_t a, unsigned width, bool sign, bool bits)
{
    unsigned step = bits ? 1 : 8;
    uint64_t result = 0;
    for (unsigned i = 0; i < width; i += step) {
        result = (result << step) | (a & source_mask(step));
        a >>= step;
    }
    return source_normalize(result, width, sign);
}

static inline unsigned bit_length(uint64_t a, unsigned width)
{
    unsigned count = 0;
    for (a &= source_mask(width); a; a >>= 1) ++count;
    return count;
}

/* The runtime supplies a live allocation. Check the address and exclusive end
   in the integer domain before a conversion to a pointer. */
static inline bool source_region(uint64_t base, uint64_t offset, uint64_t length)
{
    return base != 0 && offset <= UINT64_MAX - base && length <= UINT64_MAX - (base + offset);
}

static inline void *source_address(uint64_t base, uint64_t offset, size_t width)
{
    if (!width || width > sizeof(uint64_t) || !source_region(base, offset, width))
        source_fail();
    return (void *)(uintptr_t)(base + offset);
}

static inline uint64_t source_load(uint64_t base, uint64_t offset, size_t width)
{
    const void *address = source_address(base, offset, width);
    if (width == 1) {
        return *(const uint8_t *)address;
    }
    uint64_t value = 0;
    source_memcpy(&value, address, width);
    return value;
}

static inline void source_store(uint64_t base, uint64_t offset, uint64_t value, size_t width)
{
    void *address = source_address(base, offset, width);
    if (width == 1) {
        *(uint8_t *)address = (uint8_t)value;
        return;
    }
    source_memcpy(address, &value, width);
}

static inline void source_zero(uint64_t base, uint64_t count)
{
    if (!count) return;
    if (!source_region(base, 0, count)) source_fail();
    source_memset((void *)(uintptr_t)base, 0, (size_t)count);
}

static inline void source_copy(uint64_t base, uint64_t from, uint64_t count)
{
    if (!count) return;
    if (!source_region(base, 0, count) || !source_region(from, 0, count)) source_fail();
    source_memmove((void *)(uintptr_t)base, (const void *)(uintptr_t)from, (size_t)count);
}

static inline uint64_t source_binary32(float value)
{
    uint32_t bits;
    source_memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static inline float source_float32(uint64_t value)
{
    uint32_t bits = (uint32_t)value;
    float result;
    source_memcpy(&result, &bits, sizeof(result));
    return result;
}

#endif
