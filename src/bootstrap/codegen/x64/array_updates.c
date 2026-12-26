/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-arrays.md) */

#include "codegen/x64/x64.h"

#include <stdlib.h>

/* A factory result stays private only while all paths use it as a local array.
 * Three reads already rule out a temporary in the copy/update/copy sequence. */
typedef struct {
    unsigned char reads;
    bool fresh;
    bool exposed;
} Usage;

static void read_slot(Usage *slots, uint32_t id)
{
    if (slots[id].reads < 3)
        ++slots[id].reads;
}

static void inspect(Usage *slots, FpasInstruction op, bool count)
{
    const FpasRegisterAccess access = fpas_register_access(op);
    const uint32_t args[] = {op.a, op.b, op.c, op.d};
    for (unsigned i = 0; i < 4; ++i) {
        if ((access.read_mask & (1u << i)) == 0 || args[i] == FPAS_NONE)
            continue;
        if (count)
            read_slot(slots, args[i]);
        else
            slots[args[i]].exposed = true;
    }
    for (uint32_t i = 0; i < access.count; ++i) {
        if (count)
            read_slot(slots, access.first + i);
        else
            slots[access.first + i].exposed = true;
    }
    if (!count && access.clear != FPAS_NONE)
        slots[access.clear].exposed = true;
    if (!count && access.write != FPAS_NONE) {
        if (op.opcode == FPAS_OP_MAKE_AGGREGATE)
            slots[access.write].fresh = true;
        else
            slots[access.write].exposed = true;
    }
}

/* No edge may enter the middle of an assignment. The temporary must die
 * immediately after the result is written back into the original slot. */
static bool assignment(const FpasInstruction *ops, const bool *targets, const Usage *slots)
{
    const uint32_t tmp = ops[0].a;
    return !targets[1] && !targets[2] && slots[tmp].reads == 2 && tmp != ops[0].b &&
           ops[1].opcode == FPAS_OP_REPLACE_INDEX && ops[1].a == tmp && ops[1].b == tmp &&
           ops[2].opcode == FPAS_OP_COPY && ops[2].a == ops[0].b && ops[2].b == tmp;
}

bool fpn_array_updates(const FpnCode *code, const FpasFunction *fn, uint32_t parameters, bool **updates)
{
    *updates = NULL;
    const FpasInstruction *ops = code->program->instructions + fn->first_instruction;
    const size_t count = fn->instruction_count;
    bool found = false;
    for (size_t i = 0; i < count; ++i) {
        /* Graphs have additional capture and output windows outside the register mask. */
        if (ops[i].opcode == FPAS_OP_RUN_GRAPH)
            return true;
        found |= ops[i].opcode == FPAS_OP_REPLACE_INDEX;
    }
    if (!found)
        return true;

    Usage *slots = calloc(fn->register_count, sizeof(*slots));
    bool *sites = calloc(count, sizeof(*sites));
    if (!slots || !sites) {
        free(slots);
        free(sites);
        return false;
    }
    for (size_t i = 0; i < count; ++i) {
        const FpasInstruction op = ops[i];
        inspect(slots, op, true);
        if (op.opcode == FPAS_OP_JUMP)
            sites[op.a] = true;
        else if (op.opcode == FPAS_OP_BRANCH)
            sites[op.b] = sites[op.c] = true;
    }

    /* Replace the incoming-edge marks with update candidates as we pass them.
     * A later escape invalidates every candidate, including earlier loop iterations. */
    for (size_t i = 0; i < count; ++i) {
        const FpasInstruction op = ops[i];
        sites[i] = false;
        if (op.opcode == FPAS_OP_APPEND_ITEM && op.a == op.b) {
            slots[op.c].exposed = true;
        } else if (op.opcode == FPAS_OP_COPY && count - i >= 3 &&
                   assignment(ops + i, sites + i, slots)) {
            slots[op.a].exposed = true;
            /* A nested array or dictionary can retain an array key or value. */
            slots[ops[i + 1].c].exposed = true;
            slots[ops[i + 1].d].exposed = true;
            sites[i + 1] = true;
            i += 2;
        } else if (op.opcode == FPAS_OP_COPY && i + 1 < count && !sites[i + 1] &&
                   slots[op.a].reads == 1 &&
                   ((ops[i + 1].opcode == FPAS_OP_RETURN && ops[i + 1].a == op.a) ||
                    (ops[i + 1].opcode == FPAS_OP_LENGTH && ops[i + 1].b == op.a))) {
            /* The length consumes the temporary. A return ends this path. */
            slots[op.a].exposed = true;
        } else {
            inspect(slots, op, false);
        }
    }

    for (size_t i = 1; i < count; ++i) {
        if (!sites[i])
            continue;
        const uint32_t root = ops[i - 1].b;
        const FpasTypeDescriptor *type = fpn_type(code, fn->register_types[root]);
        sites[i] = root >= parameters && slots[root].fresh && !slots[root].exposed &&
                   type && type->kind == FPAS_TYPE_KIND_ARRAY && !fpn_managed_type(code, type->as.element);
    }
    free(slots);
    *updates = sites;
    return true;
}
