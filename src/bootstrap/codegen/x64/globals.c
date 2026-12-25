/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-globals.md) */

#include "codegen/x64/x64.h"

#include <stddef.h>

static size_t slot_offset(size_t index)
{
    return sizeof(FpnFrame) + index * sizeof(uintptr_t);
}

void fpn_place_global_data(FpnCode *code, FpnBuffer *writable, size_t image_base)
{
    size_t count = code->program->global_count;
    if (count == 0) {
        return;
    }
    if (count > (FPN_LIMIT - sizeof(FpnFrame)) / (sizeof(uintptr_t) + sizeof(uint8_t))) {
        writable->failed = true;
        return;
    }
    size_t flags = slot_offset(count);
    fpn_align(writable, sizeof(uintptr_t));
    size_t start = fpn_append(writable, NULL, flags + count);
    if (writable->failed) {
        return;
    }
    code->global_data = image_base + start;
    for (size_t index = 0; index < count; ++index) {
        const FpasGlobal *global = &code->program->globals[index];
        writable->data[start + flags + index] =
            (fpn_managed_type(code, global->type) ? 1u : 0u) | (global->mutable ? 2u : 0u);
    }
}

/* Load or store RAX at the slot address relative to the instruction pointer. */
static void slot_word(FpnCode *code, uint8_t opcode, size_t index)
{
    FPN_EMIT(code, 0x48, opcode, 0x05);
    fpn_relative(code, FPN_GLOBAL_DATA, slot_offset(index));
}

void fpn_emit_global_start(FpnCode *code)
{
    size_t count = code->program->global_count;
    if (count == 0) {
        return;
    }
    fpn_address(code, ARG0, FPN_GLOBAL_DATA, 0);
    fpn_address(code, ARG1, FPN_GLOBAL_DATA, slot_offset(0));
    fpn_address(code, ARG2, FPN_GLOBAL_DATA, slot_offset(count));
    fpn_call_import(code, FPN_global_start);
    for (size_t index = 0; index < count; ++index) {
        fpn_zero_reg(code, ARG0);
        fpn_zero_reg(code, ARG1);
        FPN_EMIT(code, 0xe8);
        fpn_relative(code, FPN_FUNCTION, code->program->globals[index].initializer);
        slot_word(code, 0x89, index);

        /* Publish the slot before the next initializer can allocate or collect. */
        uint32_t initialized = (uint32_t)index + 1;
        FPN_EMIT(code, 0xb8); /* mov eax, initialized */
        fpn_append(&code->file, &initialized, sizeof(initialized));
        FPN_EMIT(code, 0x89, 0x05); /* mov [rip + frame.count], eax */
        fpn_relative(code, FPN_GLOBAL_DATA, offsetof(FpnFrame, count));
    }
}

static void check_access(FpnCode *code, uint32_t index)
{
    FPN_EMIT(code, 0x8b, 0x05); /* mov eax, [rip + frame.count] */
    fpn_relative(code, FPN_GLOBAL_DATA, offsetof(FpnFrame, count));
    FPN_EMIT(code, 0x3d); /* cmp eax, index + 1 */
    uint32_t needed = index + 1;
    fpn_append(&code->file, &needed, sizeof(needed));
    FPN_EMIT(code, 0x0f, 0x82); /* jb uninitialized */
    fpn_relative(code, FPN_DATA, code->global_uninitialized);
    if (code->parallel && code->program->globals[index].mutable) {
        fpn_call_import(code, FPN_in_task);
        FPN_EMIT(code, 0x84, 0xc0, 0x0f, 0x85); /* test al, al; jne concurrent */
        fpn_relative(code, FPN_DATA, code->global_concurrent);
    }
}

void fpn_global_address(FpnCode *code, uint32_t index)
{
    check_access(code, index);
    fpn_address(code, ARG0, FPN_GLOBAL_DATA, slot_offset(index));
}

void fpn_global_instruction(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    bool load = instruction.opcode == FPAS_OP_GLOBAL_GET;
    uint32_t index = load ? instruction.b : instruction.a;
    check_access(code, index);
    if (code->global_places && code->program->globals[index].mutable) {
        fpn_address(code, ARG0, FPN_GLOBAL_DATA, slot_offset(index));
        fpn_call_import(code, FPN_check_root);
    }
    if (load) {
        slot_word(code, 0x8b, index);
        fpn_frame_op(code, 0x89, RAX, fpn_slot(function, instruction.a));
    } else {
        fpn_frame_op(code, 0x8b, RAX, fpn_slot(function, instruction.b));
        slot_word(code, 0x89, index);
    }
}
