/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-atomics.md) */

#ifndef FPAS_BOOTSTRAP_SOURCE_ATOMICS_H
#define FPAS_BOOTSTRAP_SOURCE_ATOMICS_H

#include "runtime/source_ops.h"

/* The caller owns the live cell. Test the integer sum before creating a pointer. */
static inline void *source_atomic_address(uint64_t base, uint64_t offset, unsigned bytes)
{
    if (!base || offset > UINT64_MAX - base || ((base + offset) & (bytes - 1)))
        fpn_raw_fail();
    return (void *)(uintptr_t)(base + offset);
}

#ifdef FPN_TARGET_OS_WINDOWS
/* Avoid a CRT header here. The runtime declares its own native imports. */
void _ReadWriteBarrier(void);
void _mm_mfence(void);
void _mm_pause(void);
long _InterlockedCompareExchange(volatile long *, long, long);
long _InterlockedExchange(volatile long *, long);
long _InterlockedExchangeAdd(volatile long *, long);
__int64 _InterlockedCompareExchange64(volatile __int64 *, __int64, __int64);
__int64 _InterlockedExchange64(volatile __int64 *, __int64);
__int64 _InterlockedExchangeAdd64(volatile __int64 *, __int64);
#pragma intrinsic(_ReadWriteBarrier, _mm_mfence, _mm_pause)
#pragma intrinsic(_InterlockedCompareExchange, _InterlockedExchange, _InterlockedExchangeAdd)
#pragma intrinsic(_InterlockedCompareExchange64, _InterlockedExchange64, _InterlockedExchangeAdd64)

/* Aligned x64 MOV orders the hardware access. The compiler barrier orders surrounding memory. */
#define SOURCE_ATOMICS(width, type, suffix) \
    static inline type source_load##width(void *p) { \
        type observed = *(volatile type *)p; _ReadWriteBarrier(); return observed; \
    } \
    static inline void source_store##width(void *p, type value) { \
        _ReadWriteBarrier(); *(volatile type *)p = value; \
    } \
    static inline type source_exchange##width(void *p, type value) { \
        return _InterlockedExchange##suffix(p, value); \
    } \
    static inline type source_add##width(void *p, type delta) { \
        return _InterlockedExchangeAdd##suffix(p, delta); \
    } \
    static inline type source_cas##width(void *p, type expected, type desired) { \
        return _InterlockedCompareExchange##suffix(p, desired, expected); \
    }
SOURCE_ATOMICS(32, long, )
SOURCE_ATOMICS(64, __int64, 64)
static inline void source_fence(void) { _ReadWriteBarrier(); _mm_mfence(); _ReadWriteBarrier(); }
static inline void source_pause(void) { _mm_pause(); }
#else
#define SOURCE_ATOMICS(width, type) \
    static inline type source_load##width(void *p) { \
        return __atomic_load_n((type *)p, __ATOMIC_ACQUIRE); \
    } \
    static inline void source_store##width(void *p, type value) { \
        __atomic_store_n((type *)p, value, __ATOMIC_RELEASE); \
    } \
    static inline type source_exchange##width(void *p, type value) { \
        return __atomic_exchange_n((type *)p, value, __ATOMIC_ACQ_REL); \
    } \
    static inline type source_add##width(void *p, type delta) { \
        return __atomic_fetch_add((type *)p, delta, __ATOMIC_ACQ_REL); \
    } \
    static inline type source_cas##width(void *p, type expected, type desired) { \
        __atomic_compare_exchange_n((type *)p, &expected, desired, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE); \
        return expected; \
    }
SOURCE_ATOMICS(32, uint32_t)
SOURCE_ATOMICS(64, uint64_t)
static inline void source_fence(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }
static inline void source_pause(void) { __builtin_ia32_pause(); }
#endif
#undef SOURCE_ATOMICS

#endif
