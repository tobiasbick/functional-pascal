/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "compiler.h"

#include <string.h>

/* Linear probing resolves collisions. A zero slot ends the search. */
static Id *string_slot(Compiler *c, const char *data, size_t length)
{
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0; i < length; ++i)
        hash = (hash ^ (uint8_t)data[i]) * UINT32_C(16777619);
    size_t mask = (size_t)c->strings.capacity * 2 - 1;
    size_t index = hash & mask;
    while (c->string_slots[index]) {
        FpasString string = c->strings.data[c->string_slots[index] - 1];
        if (string.length == length && (length == 0 || memcmp(data, string.bytes, length) == 0))
            break;
        index = (index + 1) & mask;
    }
    return &c->string_slots[index];
}

Id intern(Compiler *c, const char *data, size_t length)
{
    if (length == SIZE_MAX)
        fail(c, (Position){0}, "String too large");
    if (c->strings.count == c->strings.capacity) {
        c->strings.data = grow(c, c->strings.data, &c->strings.capacity, sizeof(FpasString));
        c->string_slots = allocate(c, (size_t)c->strings.capacity * 2, sizeof(Id));
        for (Id i = 0; i < c->strings.count; ++i) {
            FpasString string = c->strings.data[i];
            *string_slot(c, string.bytes, string.length) = i + 1;
        }
    }
    Id *slot = string_slot(c, data, length);
    if (*slot)
        return *slot - 1;
    char *text = allocate(c, length + 1, 1);
    if (length)
        memcpy(text, data, length);
    Id id = c->strings.count++;
    c->strings.data[id] = (FpasString){.bytes = text, .length = length,
                                       .usable_name = length && !memchr(text, 0, length)};
    *slot = id + 1;
    return id;
}

Id name_id(Compiler *c, const char *name)
{
    return intern(c, name, strlen(name));
}

const char *spelling(Compiler *c, Id id)
{
    return c->strings.data[id].bytes;
}
