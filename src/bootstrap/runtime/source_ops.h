/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md#native-bootstrap) */

#ifndef FPAS_BOOTSTRAP_SOURCE_OPS_H
#define FPAS_BOOTSTRAP_SOURCE_OPS_H

#include "codegen/target.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef FPN_TARGET_OS_WINDOWS
#define SOURCE_ENVIRONMENT ((uintptr_t)0)
#if defined(_MSC_VER)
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
#elif defined(FPN_TARGET_OS_LINUX)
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

uintptr_t fpn_raw_allocate(uint64_t bytes);
void fpn_raw_free(uintptr_t base);
_Noreturn void fpn_raw_fail(void);
uint64_t fpn_runtime_service(uint64_t operation, uint64_t first, uint64_t second, uint64_t third);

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
        fpn_raw_fail();
    return value;
}

static inline uint64_t source_convert(uint64_t value, unsigned width, bool source_sign, bool target_sign)
{
    if (source_sign != target_sign && (value >> 63))
        fpn_raw_fail();
    return source_checked(value, width, target_sign);
}

static inline uint64_t source_add(uint64_t left, uint64_t right, unsigned width, bool sign)
{
    uint64_t result = left + right;
    if (sign ? ((~(left ^ right) & (left ^ result)) >> 63) != 0 : result < left)
        fpn_raw_fail();
    return source_checked(result, width, sign);
}

static inline uint64_t source_sub(uint64_t left, uint64_t right, unsigned width, bool sign)
{
    uint64_t result = left - right;
    if (sign ? (((left ^ right) & (left ^ result)) >> 63) != 0 : left < right)
        fpn_raw_fail();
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
        fpn_raw_fail();
    uint64_t bits = a * b;
    return source_checked(negative ? UINT64_C(0) - bits : bits, width, sign);
}

static inline uint64_t source_division(uint64_t left, uint64_t right, unsigned width, bool sign, bool remainder)
{
    if (!right)
        fpn_raw_fail();
    if (sign) {
        if (left == (UINT64_C(1) << 63) && right == UINT64_MAX) {
            if (remainder)
                return 0;
            fpn_raw_fail();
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
        fpn_raw_fail();
    uint64_t bits = right ? (value & source_mask(width)) >> count : value << count;
    return source_normalize(bits, width, sign);
}

static inline uint64_t source_load(uint64_t base, uint64_t offset, size_t width)
{
    const void *address = (const void *)(uintptr_t)(base + offset);
    if (width == 1) {
        return *(const uint8_t *)address;
    }
    uint64_t value = 0;
    source_memcpy(&value, address, width);
    return value;
}

static inline void source_store(uint64_t base, uint64_t offset, uint64_t value, size_t width)
{
    void *address = (void *)(uintptr_t)(base + offset);
    if (width == 1) {
        *(uint8_t *)address = (uint8_t)value;
        return;
    }
    source_memcpy(address, &value, width);
}

static inline void source_zero(uint64_t base, uint64_t count)
{
    if (count)
        source_memset((void *)(uintptr_t)base, 0, (size_t)count);
}

static inline void source_copy(uint64_t base, uint64_t from, uint64_t count)
{
    if (count)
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
