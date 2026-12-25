/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#c-calls-from-runtime-routines) */

#include "codegen/x64/x64.h"

#ifdef FPN_TARGET_ABI_WIN64
static const unsigned argument_registers[] = {RCX, RDX, R8, R9};
enum { ARGUMENT_REGISTERS = 4, SHADOW_BYTES = 32 };
#else
static const unsigned argument_registers[] = {RDI, RSI, RDX, RCX, R8, R9};
enum { ARGUMENT_REGISTERS = 6, SHADOW_BYTES = 0 };
#endif

static bool raw_type(FpasTypeId type)
{
    return type == FPAS_TYPE_BOOLEAN || type == FPAS_TYPE_ADDRESS || fpn_integer_type(type);
}

/* Call a load-time bound C function with untraced word arguments from a runtime routine. Raw
 * registers hold canonical values, so each argument passes as a full word. */
bool fpn_raw_call(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    const FpasCImport *import = &code->program->c_imports[instruction.b];
    const FpasSignature *signature = &code->program->types[import->signature].as.callable;
    if (instruction.d != signature->parameter_count || instruction.d > function->register_count ||
        (signature->result_type != FPAS_TYPE_VOID && !raw_type(signature->result_type))) {
        return false;
    }
    for (uint32_t index = 0; index < instruction.d; ++index) {
        if (!raw_type(signature->parameter_types[index])) {
            return false;
        }
    }
    size_t symbol;
    if (!fpn_platform_symbol(code, instruction.b, &symbol)) {
        return false;
    }

    uint32_t stacked = instruction.d > ARGUMENT_REGISTERS ? instruction.d - ARGUMENT_REGISTERS : 0;
    uint32_t frame = (SHADOW_BYTES + stacked * 8u + 15u) & ~15u;
    fpn_reserve_stack(code, frame);
    for (uint32_t index = 0; index < stacked; ++index) {
        fpn_frame_op(code, 0x8b, RAX, fpn_slot(function, instruction.c + ARGUMENT_REGISTERS + index));
        fpn_stack_op(code, 0x89, RAX, SHADOW_BYTES + index * 8u);
    }
    for (uint32_t index = 0; index < instruction.d && index < ARGUMENT_REGISTERS; ++index) {
        fpn_frame_op(code, 0x8b, argument_registers[index], fpn_slot(function, instruction.c + index));
    }
#ifdef FPN_TARGET_ABI_SYSV
    /* A variadic callee such as makecontext reads AL as the number of vector arguments. */
    fpn_zero_reg(code, RAX);
#endif
    FPN_EMIT(code, 0xff, 0x15); /* call [rip + slot] */
    fpn_relative(code, FPN_PLATFORM_SYMBOL, symbol);
    if (frame != 0) {
        FPN_EMIT(code, 0x48, 0x81, 0xc4); /* add rsp, frame */
        fpn_append(&code->file, &frame, sizeof(frame));
    }

    if (instruction.a != FPAS_NONE) {
        /* C leaves the bits above a narrow result undefined. A C bool is zero or one. */
        FpasTypeId type = signature->result_type;
        fpn_normalize_integer(code, type == FPAS_TYPE_BOOLEAN ? FPAS_TYPE_UINT8 : type);
        fpn_frame_op(code, 0x89, RAX, fpn_slot(function, instruction.a));
    }
    return !code->file.failed;
}
