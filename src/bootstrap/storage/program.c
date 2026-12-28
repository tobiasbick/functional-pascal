/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "compiler.h"

Id function_add(Compiler *c, Function *fn)
{
    fn->type = signature(c, fn);
    FunctionTable *table = fn->checking ? &c->checked_routines : &c->functions;
    Id id = table->count;
    if (!fn->checking)
        fn->index = id;
    PUSH(c, *table, fn);
    return id;
}

static Id *constant_slot(Compiler *c, FpasConstant key)
{
    uint64_t hash = (key.value.low ^ (key.value.high * 31 + key.type)) * UINT64_C(11400714819323198485);
    size_t mask = (size_t)c->constants.capacity * 2 - 1;
    size_t index = (hash ^ (hash >> 32)) & mask;
    while (c->constant_slots[index]) {
        FpasConstant item = c->constants.data[c->constant_slots[index] - 1];
        if (item.type == key.type && item.value.low == key.value.low && item.value.high == key.value.high)
            break;
        index = (index + 1) & mask;
    }
    return &c->constant_slots[index];
}

Id constant(Compiler *c, Id type, FpasBits bits)
{
    if (c->constants.count == c->constants.capacity) {
        c->constants.data = grow(c, c->constants.data, &c->constants.capacity, sizeof(FpasConstant));
        c->constant_slots = allocate(c, (size_t)c->constants.capacity * 2, sizeof(Id));
        for (Id i = 0; i < c->constants.count; ++i)
            *constant_slot(c, c->constants.data[i]) = i + 1;
    }
    FpasConstant key = {.type = canonical_type(c, type), .value = bits};
    Id *slot = constant_slot(c, key);
    if (*slot)
        return *slot - 1;
    Id id = c->constants.count++;
    c->constants.data[id] = key;
    *slot = id + 1;
    return id;
}
