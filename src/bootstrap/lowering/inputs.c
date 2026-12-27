/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#parallel-blocks) */

#include "emit.h"

static void remap(FpasInstruction *op, const Id *registers)
{
    const FpasOperationInfo *info = fpas_operation_info(op->opcode);
    FpasRegisterAccess access = fpas_register_access(*op);
    unsigned mask = info->register_mask;
    if (op->opcode == FPAS_OP_RUN_GRAPH) {
        /* A zero capture base denotes an empty window when there are leading inputs. */
        mask = op->b == 0 ? 4u : 6u;
    } else if (op->opcode == FPAS_OP_MAKE_AGGREGATE || op->opcode == FPAS_OP_ATOMIC ||
               op->opcode == FPAS_OP_RUNTIME_SERVICE) {
        /* Operand a is an optional destination. Operand b starts the input window. */
        mask = access.count ? 3u : 1u;
    } else if (op->opcode == FPAS_OP_MAKE_VARIANT || op->opcode == FPAS_OP_MAKE_CLOSURE ||
               op->opcode == FPAS_OP_CALL || op->opcode == FPAS_OP_CALL_VALUE ||
               op->opcode == FPAS_OP_HOST_CALL || op->opcode == FPAS_OP_CALL_C) {
        /* Argument windows retain their zero sentinel when empty. */
        mask = access.count ? mask | 4u : mask & ~4u;
    }
    Id *operands[] = {&op->a, &op->b, &op->c, &op->d};
    for (unsigned i = 0; i < 4; ++i)
        if ((mask & (1u << i)) != 0 && *operands[i] != NONE)
            *operands[i] = registers[*operands[i]];
}

void compact_inputs(Generator *g, Id locals, Id registers)
{
    if (!registers)
        return;
    Function *fn = g->fn;
    Id *map = allocate(g->c, fn->registers.count, sizeof(*map));
    Id next = 0;
    for (Id i = 0; i < locals; ++i) {
        Local local = g->locals.data[i];
        if (local.slot.reg != NONE)
            map[local.slot.reg] = local.used ? next++ : NONE;
    }
    if (next == registers)
        return;
    for (Id i = registers; i < fn->registers.count; ++i)
        map[i] = next++;
    for (Id i = 0; i < fn->registers.count; ++i) {
        if (map[i] != NONE) {
            fn->registers.data[map[i]] = fn->registers.data[i];
            fn->roles.data[map[i]] = fn->roles.data[i];
        }
    }
    fn->registers.count = fn->roles.count = next;
    for (Id i = 0; i < fn->code.count; ++i)
        remap(&fn->code.data[i], map);
}
