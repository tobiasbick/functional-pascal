/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"
#include "codegen/work.h"

#include <stdio.h>
#include <stdlib.h>

void fpn_imm(FpnCode *code, unsigned reg, uint64_t value)
{
    /* A 32-bit register write zero-extends to the full register. */
    if (value <= UINT32_MAX) {
        if (reg >= 8) {
            FPN_EMIT(code, 0x41);
        }
        FPN_EMIT(code, (uint8_t)(0xb8 | (reg & 7)));
        uint32_t immediate = (uint32_t)value;
        fpn_append(&code->file, &immediate, sizeof(immediate));
        return;
    }
    FPN_EMIT(code, (uint8_t)(0x48 | (reg >> 3)), (uint8_t)(0xb8 | (reg & 7)));
    fpn_append(&code->file, &value, sizeof(value));
}

void fpn_mov(FpnCode *code, unsigned to, unsigned from)
{
    FPN_EMIT(code, (uint8_t)(0x48 | (from >> 3) << 2 | (to >> 3)), 0x89,
             (uint8_t)(0xc0 | (from & 7) << 3 | (to & 7)));
}

void fpn_zero_reg(FpnCode *code, unsigned reg)
{
    if (reg >= 8) {
        FPN_EMIT(code, 0x45);
    }
    FPN_EMIT(code, 0x31, (uint8_t)(0xc0 | (reg & 7) << 3 | (reg & 7)));
}

void fpn_frame_op(FpnCode *code, uint8_t opcode, unsigned reg, int32_t displacement)
{
    if (displacement >= INT8_MIN && displacement <= INT8_MAX) {
        FPN_EMIT(code, (uint8_t)(0x48 | (reg >> 3) << 2), opcode,
                 (uint8_t)(0x45 | (reg & 7) << 3), (uint8_t)displacement);
        return;
    }
    FPN_EMIT(code, (uint8_t)(0x48 | (reg >> 3) << 2), opcode, (uint8_t)(0x85 | (reg & 7) << 3));
    fpn_append(&code->file, &displacement, sizeof(displacement));
}

size_t fpn_frame_layout(FpnCode *code, const FpasFunction *function, uint32_t parameters,
                        size_t trace_start, uint32_t trace_count)
{
    size_t index = (size_t)(function - code->program->functions);
    const FpasDebugBinding *bindings = code->program->debug_bindings;
    size_t count = code->program->debug_binding_count;
    while (code->debug_cursor < count && bindings[code->debug_cursor].function < index) {
        ++code->debug_cursor;
    }
    size_t start = code->debug_cursor;
    while (code->debug_cursor < count && bindings[code->debug_cursor].function == index) {
        ++code->debug_cursor;
    }
    uint32_t debug_count = (uint32_t)(code->debug_cursor - start);
    uint32_t shape[] = {function->register_count, function->capture_count, parameters, trace_count};
    fpn_align(&code->file, _Alignof(uint64_t));
    size_t layout = fpn_append(&code->file, shape, sizeof(shape));
    fpn_relative(code, FPN_DATA, code->strings[function->name]);
    fpn_append(&code->file, &debug_count, sizeof(debug_count));
    /* The bootstrap publishes frame holds through reference flags without stack maps or PC tables. */
    uint32_t maps[] = {0, 0, 0, 0};
    fpn_append(&code->file, maps, sizeof(maps));
    for (uint32_t i = 0; i < trace_count; ++i) {
        const FpasTracePoint *point = &code->program->trace[trace_start + i];
        uint32_t data[] = {point->instruction, point->line};
        fpn_append(&code->file, data, sizeof(data));
        fpn_relative(code, FPN_DATA, code->strings[point->path]);
    }
    for (size_t i = start; i < code->debug_cursor; ++i) {
        const FpasDebugBinding *binding = &bindings[i];
        uint32_t slot = binding->slot;
        FpasTypeId type = fpas_register_role(function, slot) == FPAS_ROLE_BORROW ?
            FPAS_NONE : fpn_storage_type(code, function->register_types[slot]);
        uint32_t data[] = {slot, binding->first, binding->past, type};
        fpn_append(&code->file, data, sizeof(data));
        fpn_relative(code, FPN_DATA, code->strings[binding->name]);
    }
    return layout;
}

void fpn_trace_instruction(FpnCode *code, uint32_t pc)
{
    /* mov DWORD PTR [rbp + displacement], pc */
    int32_t displacement = (int32_t)offsetof(FpnFrame, instruction) - (int32_t)sizeof(FpnFrame);
    FPN_EMIT(code, 0xc7, 0x85);
    fpn_append(&code->file, &displacement, sizeof(displacement));
    fpn_append(&code->file, &pc, sizeof(pc));
    if (code->program->debug) {
        fpn_frame_op(code, 0x8d, ARG0, -(int32_t)sizeof(FpnFrame));
        fpn_call_import(code, FPN_debug_tick);
    }
}

void fpn_stack_op(FpnCode *code, uint8_t opcode, unsigned reg, uint32_t displacement)
{
    FPN_EMIT(code, (uint8_t)(0x48 | (reg >> 3) << 2), opcode, (uint8_t)(0x84 | (reg & 7) << 3), 0x24);
    fpn_append(&code->file, &displacement, sizeof(displacement));
}

void fpn_relative(FpnCode *code, FpnTarget target, size_t index)
{
    if (code->file.failed) {
        return;
    }
    if (code->fixup_count == code->fixup_capacity) {
        size_t capacity = code->fixup_capacity == 0 ? 64 : code->fixup_capacity * 2;
        if (capacity > FPN_LIMIT / sizeof(*code->fixups)) {
            code->file.failed = true;
            return;
        }
        FpnFixup *entries = realloc(code->fixups, capacity * sizeof(*code->fixups));
        if (entries == NULL) {
            code->file.failed = true;
            return;
        }
        code->fixups = entries;
        code->fixup_capacity = capacity;
    }
    size_t offset = fpn_append(&code->file, NULL, target == FPN_FUNCTION_OFFSET ? 8 : 4);
    code->fixups[code->fixup_count++] = (FpnFixup){offset, index, target};
}

void fpn_call_import(FpnCode *code, FpnImport import)
{
    if (code->lowering_runtime_routine && import != FPN_raw_fail &&
        import != FPN_raw_allocate && import != FPN_raw_free) {
        fputs("fpas-native: a runtime routine emitted a managed import\n", stderr);
        code->file.failed = true;
        return;
    }
    FPN_EMIT(code, 0xe8);
    fpn_relative(code, FPN_IMPORT, import);
}

void fpn_address(FpnCode *code, unsigned reg, FpnTarget target, size_t index)
{
    FPN_EMIT(code, (uint8_t)(0x48 | (reg >> 3) << 2), 0x8d, (uint8_t)(0x05 | (reg & 7) << 3));
    fpn_relative(code, target, index);
}

bool fpn_patch_fixups(FpnCode *code, uint64_t code_base)
{
    const FpnFixupWork work = {
        .image = code->file.data, .size = code->file.length, .base = code_base,
        .fixups = code->fixups, .count = code->fixup_count,
        .functions = code->functions, .function_count = code->program->function_count,
        .instructions = code->instructions, .instruction_count = code->program->instruction_count,
        .imports = code->import_slots, .overrides = code->runtime_entries, .import_count = FPN_IMPORT_COUNT,
        .platform_slots = code->platform_symbols == NULL ? NULL : &code->platform_symbols[0].slot,
        .platform_count = code->platform_symbol_count, .platform_stride = sizeof(*code->platform_symbols),
        .object_offset = code->object_offset, .hooks = code->runtime_hooks, .hook_count = FPAS_RUNTIME_ENTRY_MAX + 1,
        .callbacks = code->callbacks, .symbol_cache = code->symbol_cache,
        .symbol_count = code->symbol_cache_count, .global_data = code->global_data
    };
    if (!fpn_bootstrap_fixups(&work)) {
        fputs("fpas-native: cannot apply native code fixups\n", stderr);
        return false;
    }
    return true;
}
