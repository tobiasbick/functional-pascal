/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

void add_local(Generator *g, Id name, Value storage, bool mutable, bool borrow)
{
    PUSH(g->c, g->locals, ((Local){.name = name, .slot = storage, .mutable = mutable, .borrow = borrow,
                                .binding = g->c->binding_count++}));
}

Id reference_type(Generator *g, Reference ref)
{
    switch (ref.kind) {
    case REF_LOCAL: return g->locals.data[ref.id].slot.type;
    case REF_GLOBAL: return g->c->globals.data[ref.id]->type;
    case REF_TYPE: case REF_VARIANT: return ref.id;
    default: return NONE;
    }
}

Value read_binding(Generator *g, Reference ref, Position pos)
{
    /* A try exit ends body borrows before postconditions. Its success path still needs them. */
    if (!g->contract)
        check_borrow_read(g, ref, pos, g->borrows.count);
    Id type = reference_type(g, ref);
    if (ref.kind == REF_LOCAL) {
        g->locals.data[ref.id].used = true;
        Local local = g->locals.data[ref.id];
        if (local.unavailable)
            fail(g->c, pos, g->fn->parallel_node || g->fn->trim_captures ?
                "A parallel initializer cannot capture a mutable or resource binding" :
                "Closures can only capture immutable value bindings");
        if (owned_type(g->c, type))
            return local.slot;
        if (!local.borrow)
            return copy_value(g, local.slot);
        Value result = slot(g, type);
        EMIT(g, LOAD_BORROW, result.reg, local.slot.reg, 0, 0);
        return result;
    }
    Value result = slot(g, type);
    EMIT(g, GLOBAL_GET, result.reg, ref.id, 0, 0);
    return result;
}
