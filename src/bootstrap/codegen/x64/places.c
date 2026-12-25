/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"

static void load(FpnCode *code, const FpasFunction *function, unsigned reg, uint32_t index)
{
    fpn_frame_op(code, 0x8b, reg, fpn_slot(function, index));
}

static void check_local(FpnCode *code, const FpasFunction *function, const bool *local_places, uint32_t index)
{
    if (index != FPAS_NONE && local_places[index]) {
        fpn_frame_op(code, 0x8d, ARG0, fpn_slot(function, index));
        fpn_call_import(code, FPN_check_root);
    }
}

void fpn_check_access(FpnCode *code, const FpasFunction *function, FpasInstruction instruction,
                      const bool *local_places)
{
    if (instruction.opcode == FPAS_OP_RUN_GRAPH) {
        const FpasGraph *graph = &code->program->graphs[instruction.a];
        for (uint32_t i = 0; i < graph->capture_count; ++i) {
            check_local(code, function, local_places, instruction.b + i);
        }
        for (uint32_t i = 0; i < graph->node_count; ++i) {
            check_local(code, function, local_places, instruction.c + i);
        }
        return;
    }
    FpasRegisterAccess access = fpas_register_access(instruction);
    const uint32_t operands[] = {instruction.a, instruction.b, instruction.c, instruction.d};
    if (instruction.opcode != FPAS_OP_LOCAL_PLACE) {
        for (unsigned i = 0; i < 4; ++i) {
            if ((access.read_mask & (1u << i)) != 0) {
                check_local(code, function, local_places, operands[i]);
            }
        }
    }
    for (uint32_t i = 0; i < access.count; ++i) {
        uint32_t slot = access.first + i;
        if (fpas_register_role(function, slot) == FPAS_ROLE_BORROW) {
            load(code, function, ARG0, slot);
            fpn_call_import(code, FPN_check_borrow);
        } else {
            check_local(code, function, local_places, slot);
        }
    }
    check_local(code, function, local_places, access.clear == FPAS_NONE ? access.write : access.clear);
}

bool fpn_place_instruction(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    uint32_t a = instruction.a, b = instruction.b, c = instruction.c;
    switch (instruction.opcode) {
    case FPAS_OP_LOCAL_PLACE:
        fpn_frame_op(code, 0x8d, ARG0, fpn_slot(function, b));
        fpn_call_import(code, FPN_place_root);
        break;
    case FPAS_OP_GLOBAL_PLACE:
        fpn_global_address(code, b);
        fpn_call_import(code, FPN_place_root);
        break;
    case FPAS_OP_FIELD_PLACE: case FPAS_OP_INDEX_PLACE: {
        bool field = instruction.opcode == FPAS_OP_FIELD_PLACE;
        const FpasTypeDescriptor *layout = fpn_type(code, function->register_types[b]);
        bool dict = !field && layout->kind == FPAS_TYPE_KIND_DICTIONARY;
        load(code, function, ARG0, b);
        if (field) {
            fpn_imm(code, ARG1, c);
        } else {
            if (dict && !fpn_comparable(code, layout->as.pair.first)) {
                return false;
            }
            load(code, function, ARG1, c);
        }
        fpn_imm(code, ARG2, dict ? FPN_PLACE_KEY : FPN_PLACE_SLOT);
        fpn_imm(code, ARG3, dict && fpn_managed_type(code, function->register_types[c]));
        fpn_call_import(code, FPN_place_extend);
        break;
    }
    case FPAS_OP_BORROW:
        if (c == FPAS_MODE_RESOURCE) {
            load(code, function, RAX, b);
        } else {
            load(code, function, ARG0, b);
            fpn_imm(code, ARG1, 0);
            fpn_call_import(code, FPN_borrow_begin);
        }
        break;
    case FPAS_OP_LOAD_BORROW:
        load(code, function, ARG0, b);
        fpn_call_import(code, FPN_borrow_load);
        break;
    case FPAS_OP_STORE_BORROW:
        load(code, function, ARG0, a);
        load(code, function, ARG1, b);
        fpn_call_import(code, FPN_borrow_store);
        return true;
    case FPAS_OP_END_BORROW:
        load(code, function, ARG0, a);
        fpn_call_import(code, FPN_borrow_end);
        fpn_imm(code, RAX, 0);
        break;
    default:
        return false;
    }
    fpn_frame_op(code, 0x89, RAX, fpn_slot(function, a));
    return true;
}
