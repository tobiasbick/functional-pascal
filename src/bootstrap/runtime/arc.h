/* [Documentation](../../../docs/pascal/program-structure/compiler/native-layout.md) */

#ifndef FPAS_RUNTIME_ARC_H
#define FPAS_RUNTIME_ARC_H

#include "runtime/heap.h"

enum { FPN_HEAP_CACHE_SIZE = 1024 };

typedef struct {
    Object *const *slots;
    size_t count;
} FpnRootSpan;

typedef struct {
    Object *objects, *pending;
    size_t live, peak, acquired, released;
    uintptr_t *buckets;
    size_t capacity, indexed, used;
    size_t threshold, commits, root_visits;
    uint8_t stress, audit, root_mode;
    Object *lookup_cache[FPN_HEAP_CACHE_SIZE];
    Object *candidates;
    size_t limit;
    Object *weak;
    Object *dead;
    size_t recovered, reused, settles, settle_ns;
} FpnHeapState;

enum {
    FPN_HEAP_OBJECTS = 0,
    FPN_HEAP_PENDING = 8,
    FPN_HEAP_LIVE = 16,
    FPN_HEAP_PEAK = 24,
    FPN_HEAP_ACQUIRED = 32,
    FPN_HEAP_RELEASED = 40,
    FPN_HEAP_BUCKETS = 48,
    FPN_HEAP_CAPACITY = 56,
    FPN_HEAP_INDEXED = 64,
    FPN_HEAP_USED = 72,
    FPN_HEAP_THRESHOLD = 80,
    FPN_HEAP_COMMITS = 88,
    FPN_HEAP_ROOT_VISITS = 96,
    FPN_HEAP_STRESS = 104,
    FPN_HEAP_AUDIT = 105,
    FPN_HEAP_ROOT_MODE = 106,
    FPN_HEAP_LOOKUP_CACHE = 112,
    FPN_HEAP_CANDIDATES = 8304,
    FPN_HEAP_LIMIT = 8312,
    FPN_HEAP_WEAK = 8320,
    FPN_HEAP_DEAD = 8328,
    FPN_HEAP_RECOVERED = 8336,
    FPN_HEAP_REUSED = 8344,
    FPN_HEAP_SETTLES = 8352,
    FPN_HEAP_SETTLE_NS = 8360
};

#endif
