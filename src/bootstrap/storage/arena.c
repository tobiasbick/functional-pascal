/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "compiler.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

union Allocation {
    struct {
        Allocation *next;
        size_t remaining;
    } header;
#if defined(_MSC_VER) && !defined(__clang__)
    /* MSVC C headers may omit max_align_t. These cover the arena's object types. */
    uint64_t integer_alignment;
    long double real_alignment;
#else
    max_align_t alignment;
#endif
};

void *allocate(Compiler *c, size_t count, size_t width)
{
    enum { BLOCK_BYTES = 64 * 1024 };
    const size_t alignment = _Alignof(Allocation);
    if (width && count > (SIZE_MAX - sizeof(Allocation) - (alignment - 1)) / width)
        fail(c, (Position){0}, "Compiler storage size overflow");
    size_t bytes = count * width;
    size_t size = bytes ? (bytes + alignment - 1) / alignment * alignment : alignment;
    Allocation *memory = c->allocations;
    if (!memory || size > memory->header.remaining) {
        size_t capacity = size > BLOCK_BYTES ? size : BLOCK_BYTES;
        memory = calloc(1, sizeof(*memory) + capacity);
        if (!memory)
            fail(c, (Position){0}, "Out of memory");
        memory->header.next = c->allocations;
        memory->header.remaining = capacity;
        c->allocations = memory;
    }
    memory->header.remaining -= size;
    return (unsigned char *)(memory + 1) + memory->header.remaining;
}

void *grow(Compiler *c, const void *old, uint32_t *capacity, size_t width)
{
    uint32_t before = *capacity;
    if (before > UINT32_MAX / 2)
        fail(c, (Position){0}, "Too many compiler entries");
    uint32_t after = before ? before * 2 : 8;
    void *memory = allocate(c, after, width);
    if (before)
        memcpy(memory, old, before * width);
    *capacity = after;
    return memory;
}

void release_compiler(Compiler *c)
{
    for (Id i = 0; i < c->units.count; ++i) {
        free(c->units.data[i]->tokens.data);
        free(c->units.data[i]->source);
    }
    while (c->allocations) {
        Allocation *memory = c->allocations;
        c->allocations = memory->header.next;
        free(memory);
    }
    free(c);
}
