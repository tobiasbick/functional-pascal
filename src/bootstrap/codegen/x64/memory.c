/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"

#include <stdio.h>
#include <stdlib.h>

static void load(FpnCode *code, const FpasFunction *function, unsigned reg, uint32_t index)
{
    fpn_frame_op(code, 0x8b, reg, fpn_slot(function, index));
}

static void save(FpnCode *code, const FpasFunction *function, uint32_t index)
{
    fpn_frame_op(code, 0x89, RAX, fpn_slot(function, index));
}

static void load_indexed(FpnCode *code, const FpasFunction *function, FpasInstruction instruction, bool byte)
{
    load(code, function, RCX, instruction.b);
    load(code, function, RDX, instruction.c);
    if (byte) {
        FPN_EMIT(code, 0x48, 0x0f, 0xb6, 0x04, 0x11); /* movzx rax, byte [rcx + rdx] */
    } else {
        FPN_EMIT(code, 0x48, 0x8b, 0x04, 0x11); /* mov rax, [rcx + rdx] */
    }
    save(code, function, instruction.a);
}

static void store_indexed(FpnCode *code, const FpasFunction *function, FpasInstruction instruction, bool byte)
{
    load(code, function, RCX, instruction.a);
    load(code, function, RDX, instruction.b);
    load(code, function, RAX, instruction.c);
    if (byte) {
        FPN_EMIT(code, 0x88, 0x04, 0x11); /* mov byte [rcx + rdx], al */
    } else {
        FPN_EMIT(code, 0x48, 0x89, 0x04, 0x11); /* mov [rcx + rdx], rax */
    }
}

/* Emit untraced memory access and addresses of static text or callback stubs. */
bool fpn_raw_memory(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    switch (instruction.opcode) {
    case FPAS_OP_RUNTIME_STACK:
        code->runtime_stack += instruction.b;
        fpn_frame_op(code, 0x8d, RAX, fpn_slot(function, 0) - (int32_t)code->runtime_stack);
        save(code, function, instruction.a);
        return true;
    case FPAS_OP_RUNTIME_SERVICE:
        fputs("fpas-native: runtime services require the bundled runtime image\n", stderr);
        return false;
    case FPAS_OP_RUNTIME_IMAGE:
        fputs("fpas-native: runtime image addresses require the bundled runtime image\n", stderr);
        return false;
    case FPAS_OP_INVOKE_NATIVE:
        load(code, function, ARG0, instruction.c);
        load(code, function, ARG1, instruction.d);
        load(code, function, RAX, instruction.b);
        FPN_EMIT(code, 0xff, 0xd0); /* call rax */
        save(code, function, instruction.a);
        return true;
    case FPAS_OP_STATIC_TEXT:
        /* The string table stores each text with a terminating NUL in the read-only image. */
        fpn_address(code, RAX, FPN_DATA, code->strings[instruction.b]);
        save(code, function, instruction.a);
        return true;
    case FPAS_OP_RUNTIME_CALLBACK:
        if (code->callbacks == NULL) {
            code->callbacks = calloc(code->program->function_count, sizeof(*code->callbacks));
            if (code->callbacks == NULL) {
                fputs("fpas-native: cannot allocate runtime callback table\n", stderr);
                return false;
            }
        }
        code->callbacks[instruction.b] = SIZE_MAX;
        fpn_address(code, RAX, FPN_CALLBACK, instruction.b);
        save(code, function, instruction.a);
        return true;
    case FPAS_OP_ALLOC:
        load(code, function, ARG0, instruction.b);
        fpn_call_import(code, FPN_raw_allocate);
        save(code, function, instruction.a);
        return true;
    case FPAS_OP_FREE:
        load(code, function, ARG0, instruction.a);
        fpn_call_import(code, FPN_raw_free);
        return true;
    case FPAS_OP_LOAD_U8:
        load_indexed(code, function, instruction, true);
        return true;
    case FPAS_OP_LOAD_U64:
    case FPAS_OP_LOAD_ADDRESS:
        load_indexed(code, function, instruction, false);
        return true;
    case FPAS_OP_STORE_U8:
        store_indexed(code, function, instruction, true);
        return true;
    case FPAS_OP_STORE_U64:
    case FPAS_OP_STORE_ADDRESS:
        store_indexed(code, function, instruction, false);
        return true;
    case FPAS_OP_ZERO_MEMORY:
#ifdef FPN_TARGET_ABI_WIN64
        FPN_EMIT(code, 0x57); /* push rdi */
#endif
        load(code, function, RDI, instruction.a);
        load(code, function, RCX, instruction.b);
        fpn_zero_reg(code, RAX);
        FPN_EMIT(code, 0xf3, 0xaa); /* rep stosb */
#ifdef FPN_TARGET_ABI_WIN64
        FPN_EMIT(code, 0x5f); /* pop rdi */
#endif
        return true;
    case FPAS_OP_COPY_MEMORY:
#ifdef FPN_TARGET_ABI_WIN64
        FPN_EMIT(code, 0x57, 0x56); /* push rdi; push rsi */
#endif
        load(code, function, RDI, instruction.a);
        load(code, function, RSI, instruction.b);
        load(code, function, RCX, instruction.c);
        FPN_EMIT(code, 0xf3, 0xa4); /* rep movsb */
#ifdef FPN_TARGET_ABI_WIN64
        FPN_EMIT(code, 0x5e, 0x5f); /* pop rsi; pop rdi */
#endif
        return true;
    default:
        return false;
    }
}
