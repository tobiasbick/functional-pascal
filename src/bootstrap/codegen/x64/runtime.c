/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"
#include "verify/instructions/instruction.h"

#include <limits.h>
#include <stdio.h>

/* Windows x64 stack guards need a probe for every 4 KiB, independent of image alignment. */
enum { STACK_PROBE_BYTES = 4096 };

void fpn_reserve_stack(FpnCode *code, uint32_t bytes)
{
    if (bytes >= STACK_PROBE_BYTES) {
        fpn_imm(code, RAX, bytes / STACK_PROBE_BYTES);
        /* Touch each page before moving below it. This preserves the stack guard. */
        FPN_EMIT(code, 0x48, 0x81, 0xec, 0x00, 0x10, 0x00, 0x00,
                 0xf6, 0x04, 0x24, 0x00, 0x48, 0xff, 0xc8, 0x75, 0xf0);
        bytes %= STACK_PROBE_BYTES;
    }
    if (bytes != 0) {
        FPN_EMIT(code, 0x48, 0x81, 0xec);
        fpn_append(&code->file, &bytes, sizeof(bytes));
    }
}

void fpn_reserve_frame(FpnCode *code, const FpasFunction *function, uint32_t scratch)
{
    uint64_t total = (uint64_t)(-(int64_t)fpn_slot(function, 0)) + (uint64_t)scratch +
                     (uint64_t)FPN_FRAME_RESERVE + 15u;
    if (total > (uint64_t)INT32_MAX) {
        code->file.failed = true;
        return;
    }
    uint32_t bytes = (uint32_t)total & ~15u;
    fpn_reserve_stack(code, bytes);
    code->runtime_stack = 0;
}

/* Copy value parameters from the live argument pointer into raw slots.
 * ARG0 is RCX on Windows and RDI on System V. fpn_reserve_frame leaves it intact. */
void fpn_runtime_copy_arguments(FpnCode *code, const FpasFunction *function, uint32_t parameters)
{
    for (uint32_t index = 0; index < parameters; ++index) {
        uint32_t displacement = index * 8u;
        if (displacement == 0) {
#ifdef FPN_TARGET_ABI_WIN64
            FPN_EMIT(code, 0x48, 0x8b, 0x01); /* mov rax, [rcx] */
#else
            FPN_EMIT(code, 0x48, 0x8b, 0x07); /* mov rax, [rdi] */
#endif
        } else {
#ifdef FPN_TARGET_ABI_WIN64
            FPN_EMIT(code, 0x48, 0x8b, 0x81); /* mov rax, [rcx+disp32] */
#else
            FPN_EMIT(code, 0x48, 0x8b, 0x87); /* mov rax, [rdi+disp32] */
#endif
            fpn_append(&code->file, &displacement, sizeof(displacement));
        }
        fpn_frame_op(code, 0x89, RAX, fpn_slot(function, index));
    }
}

/* Call the native failure exit. The caller jumps or falls into this stub. */
size_t fpn_raw_failure_stub(FpnCode *code)
{
    size_t stub = code->file.length;
    fpn_call_import(code, FPN_raw_fail);
    FPN_EMIT(code, 0x0f, 0x0b);
    return stub;
}

#ifdef FPN_TARGET_ABI_WIN64
enum { FPN_STUB_SHADOW = 32 };
static const unsigned fpn_stub_args[] = {RCX, RDX, R8, R9};
#else
enum { FPN_STUB_SHADOW = 0 };
static const unsigned fpn_stub_args[] = {RDI, RSI, RDX, RCX, R8, R9};
#endif

static uint32_t stub_frame(uint32_t arity)
{
    uint32_t bytes = FPN_STUB_SHADOW + arity * 8u;
    return (bytes + 15u) & ~15u;
}

static void emit_stub(FpnCode *code, size_t function, uint32_t arity)
{
    uint32_t signature_id = code->program->functions[function].signature;
    const FpasSignature *signature = &code->program->types[signature_id].as.callable;
    uint32_t bytes = stub_frame(arity);
    FPN_EMIT(code, 0x55, 0x48, 0x89, 0xe5); /* push rbp; mov rbp, rsp */
    fpn_reserve_stack(code, bytes);
    if (arity == 0) {
        fpn_zero_reg(code, ARG0);
    } else {
        for (uint32_t index = 0; index < arity; ++index) {
            int32_t displacement = (int32_t)index * 8 - (int32_t)arity * 8;
            const uint32_t registers = sizeof(fpn_stub_args) / sizeof(*fpn_stub_args);
            unsigned reg = RAX;
            if (index < registers) {
                reg = fpn_stub_args[index];
            } else {
                uint32_t offset = 16u + FPN_STUB_SHADOW + (index - registers) * 8u;
                fpn_frame_op(code, 0x8b, RAX, (int32_t)offset);
            }
            FpasTypeId type = signature->parameter_types[index];
            if (type == FPAS_TYPE_BOOLEAN || (fpn_integer_type(type) &&
                type != FPAS_TYPE_INT64 && type != FPAS_TYPE_UINT64)) {
                if (reg != RAX)
                    fpn_mov(code, RAX, reg);
                fpn_normalize_integer(code, type == FPAS_TYPE_BOOLEAN ? FPAS_TYPE_UINT8 : type);
                reg = RAX;
            }
            fpn_frame_op(code, 0x89, reg, displacement);
        }
        fpn_frame_op(code, 0x8d, ARG0, -(int32_t)arity * 8);
    }
    fpn_zero_reg(code, ARG1);
    FPN_EMIT(code, 0xe8);
    fpn_relative(code, FPN_FUNCTION, function);
    FPN_EMIT(code, 0xc9, 0xc3); /* leave; ret */
}

static FpnImport entry_import(uint32_t entry)
{
    switch (entry) {
    case FPAS_RUNTIME_ENTRY_RAW_ALLOCATE: return FPN_raw_allocate;
    case FPAS_RUNTIME_ENTRY_RAW_FREE: return FPN_raw_free;
    case FPAS_RUNTIME_ENTRY_SET_EXIT_CODE: return FPN_set_exit_code;
    case FPAS_RUNTIME_ENTRY_FOREIGN_FLOAT: return FPN_foreign_float;
    case FPAS_RUNTIME_ENTRY_BOX_NUMBER: return FPN_box_number;
    case FPAS_RUNTIME_ENTRY_C_STRING: return FPN_cstr;
    case FPAS_RUNTIME_ENTRY_C_FLOAT_ARGUMENT: return FPN_c_float_argument;
    case FPAS_RUNTIME_ENTRY_C_POINTER_ARGUMENT: return FPN_c_pointer_argument;
    case FPAS_RUNTIME_ENTRY_C_POINTER_RESULT: return FPN_c_pointer_result;
    default: return FPN_IMPORT_COUNT;
    }
}

bool fpn_emit_runtime_entries(FpnCode *code)
{
    for (size_t index = 0; index < code->program->function_count; ++index) {
        const FpasFunction *function = &code->program->functions[index];
        uint32_t entry = fpas_function_entry(function->flags);
        bool callback = code->callbacks != NULL && code->callbacks[index] == SIZE_MAX;
        if (entry == 0 && !callback) {
            continue;
        }
        FpnImport import = entry_import(entry);
        const FpasSignature *signature = &code->program->types[function->signature].as.callable;
        if (entry != 0 && !fpas_runtime_entry_matches(signature, entry)) {
            fputs("fpas-native: invalid runtime entry contract\n", stderr);
            return false;
        }
        uint32_t arity = signature->parameter_count;
        size_t *import_target = import == FPN_IMPORT_COUNT ? NULL : &code->runtime_entries[import];
        size_t *hook_target = entry < FPAS_RUNTIME_ENTRY_OWNER_ATTACH ? NULL : &code->runtime_hooks[entry];
        if (arity > (INT32_MAX - 64u) / 8u ||
            (import_target && *import_target != SIZE_MAX) || (hook_target && *hook_target != SIZE_MAX)) {
            fputs("fpas-native: invalid runtime stub\n", stderr);
            return false;
        }
        if (import_target)
            *import_target = code->file.length;
        if (hook_target)
            *hook_target = code->file.length;
        if (callback) {
            code->callbacks[index] = code->file.length;
        }
        emit_stub(code, index, arity);
        if (code->file.failed) {
            return false;
        }
    }
    return !code->file.failed;
}

bool fpn_bind_runtime_hooks(FpnCode *code)
{
    code->direct_objects = !code->program->debug;
    for (size_t index = 0; index < code->program->function_count; ++index) {
        uint32_t entry = fpas_function_entry(code->program->functions[index].flags);
        if (entry != 0)
            code->direct_objects = false;
        if (entry >= FPAS_RUNTIME_ENTRY_OWNER_ATTACH) {
            fpn_imm(code, ARG0, entry);
            fpn_address(code, ARG1, FPN_RUNTIME_HOOK, entry);
            fpn_call_import(code, FPN_use_runtime_hook);
        }
    }
    return !code->file.failed;
}
