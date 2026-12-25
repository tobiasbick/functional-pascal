/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"

/* These SSE operations use xmm0 and one operand in the current frame. */
static void sse_slot(FpnCode *code, uint8_t prefix, uint8_t opcode, int32_t displacement)
{
    FPN_EMIT(code, prefix, 0x0f, opcode, 0x85);
    fpn_append(&code->file, &displacement, sizeof(displacement));
}

bool fpn_sse32(FpnCode *code, uint32_t operation, int32_t target, int32_t left, int32_t right)
{
    uint8_t opcode;
    switch (operation) {
    case 0:
        fpn_zero_reg(code, RAX);
        fpn_frame_op(code, 0x89, RAX, target);
        FPN_EMIT(code, 0x0f, 0xae, 0x9d); /* stmxcsr [rbp + target] */
        fpn_append(&code->file, &target, sizeof(target));
        return !code->file.failed;
    case FPAS_OP_ADD: opcode = 0x58; break; /* addss */
    case FPAS_OP_SUB: opcode = 0x5c; break; /* subss */
    case FPAS_OP_MUL: opcode = 0x59; break; /* mulss */
    case FPAS_OP_DIV: opcode = 0x5e; break; /* divss */
    default: return false;
    }
    sse_slot(code, 0xf3, 0x10, left); /* movss xmm0, [rbp + left] */
    sse_slot(code, 0xf3, opcode, right);
    FPN_EMIT(code, 0x66, 0x0f, 0x7e, 0xc0); /* movd eax, xmm0 */
    fpn_frame_op(code, 0x89, RAX, target);
    return !code->file.failed;
}

static void jump_on(FpnCode *code, uint8_t condition, size_t handler)
{
    FPN_EMIT(code, 0x0f, condition);
    fpn_relative(code, FPN_DATA, handler);
}

static void begin_float_environment(FpnCode *code)
{
    if (!code->program->c_import_count)
        return;
    /* A foreign call can change MXCSR. Run FPAS operations with nearest-even rounding,
       masked exceptions, and gradual underflow while retaining the caller's environment. */
    FPN_EMIT(code, 0x48, 0x83, 0xec, 0x10,                 /* sub rsp, 16 */
             0x0f, 0xae, 0x1c, 0x24,                     /* stmxcsr [rsp] */
             0xc7, 0x44, 0x24, 0x04, 0x80, 0x1f, 0, 0, /* mov dword [rsp + 4], 0x1f80 */
             0x0f, 0xae, 0x54, 0x24, 0x04);              /* ldmxcsr [rsp + 4] */
}

static void end_float_environment(FpnCode *code)
{
    if (!code->program->c_import_count)
        return;
    FPN_EMIT(code, 0x0f, 0xae, 0x14, 0x24,       /* ldmxcsr [rsp] */
             0x48, 0x8d, 0x64, 0x24, 0x10);      /* lea rsp, [rsp + 16], preserving flags */
}

bool fpn_float64(FpnCode *code, FpasInstruction instruction, int32_t target, int32_t left, int32_t right)
{
    if (instruction.opcode == FPAS_OP_NEG) {
        fpn_frame_op(code, 0x8b, RAX, left);
        FPN_EMIT(code, 0x48, 0x0f, 0xba, 0xf8, 63); /* btc rax, 63: flip the sign bit. */
        fpn_frame_op(code, 0x89, RAX, target);
        return true;
    }

    sse_slot(code, 0xf2, 0x10, left); /* movsd */
    uint8_t opcode;
    switch (instruction.opcode) {
    case FPAS_OP_COMPARE: {
        static const uint8_t conditions[] = {0x94, 0x95, 0x92, 0x96, 0x97, 0x93};
        begin_float_environment(code);
        sse_slot(code, 0x66, 0x2e, right); /* ucomisd: both operands are finite. */
        end_float_environment(code);
        FPN_EMIT(code, 0x0f, conditions[instruction.d], 0xc0, 0x0f, 0xb6, 0xc0);
        fpn_frame_op(code, 0x89, RAX, target);
        return true;
    }
    case FPAS_OP_ADD: opcode = 0x58; break; /* addsd */
    case FPAS_OP_SUB: opcode = 0x5c; break; /* subsd */
    case FPAS_OP_MUL: opcode = 0x59; break; /* mulsd */
    case FPAS_OP_DIV:
        fpn_frame_op(code, 0x8b, RAX, right);
        FPN_EMIT(code, 0x48, 0xd1, 0xe0); /* shl rax, 1: test both signs of zero. */
        jump_on(code, 0x84, code->float_zero_divisor);
        opcode = 0x5e; /* divsd */
        break;
    default: return false;
    }

    begin_float_environment(code);
    sse_slot(code, 0xf2, opcode, right);
    end_float_environment(code);
    FPN_EMIT(code, 0x66, 0x48, 0x0f, 0x7e, 0xc0); /* movq rax, xmm0 */
    FPN_EMIT(code, 0x48, 0xd1, 0xe0, 0x48, 0xc1, 0xe8, 53); /* Extract the 11 exponent bits. */
    FPN_EMIT(code, 0x3d, 0xff, 0x07, 0, 0); /* cmp eax, 2047: reject infinities and NaNs. */
    jump_on(code, 0x84, code->float_overflow);
    sse_slot(code, 0xf2, 0x11, target); /* movsd */
    return true;
}

void fpn_int64_to_float64(FpnCode *code, int32_t target, int32_t source)
{
    begin_float_environment(code);
    FPN_EMIT(code, 0xf2, 0x48, 0x0f, 0x2a, 0x85); /* cvtsi2sd xmm0, [rbp + source] */
    fpn_append(&code->file, &source, sizeof(source));
    end_float_environment(code);
    sse_slot(code, 0xf2, 0x11, target);
}

static void compare_bound(FpnCode *code, uint64_t bits, uint8_t condition)
{
    fpn_imm(code, RAX, bits);
    FPN_EMIT(code, 0x66, 0x48, 0x0f, 0x6e, 0xc8); /* movq xmm1, rax */
    begin_float_environment(code);
    FPN_EMIT(code, 0x66, 0x0f, 0x2e, 0xc1); /* ucomisd xmm0, xmm1 */
    end_float_environment(code);
    jump_on(code, condition, code->float_conversion);
}

void fpn_float64_to_int64(FpnCode *code, int32_t target, int32_t source)
{
    sse_slot(code, 0xf2, 0x10, source);
    compare_bound(code, UINT64_C(0x43e0000000000000), 0x83); /* x >= 2^63 */
    compare_bound(code, UINT64_C(0xc3e0000000000000), 0x82); /* x < -2^63 */
    begin_float_environment(code);
    FPN_EMIT(code, 0xf2, 0x48, 0x0f, 0x2c, 0xc0); /* cvttsd2si rax, xmm0 */
    FPN_EMIT(code, 0xf2, 0x48, 0x0f, 0x2a, 0xc8); /* cvtsi2sd xmm1, rax */
    FPN_EMIT(code, 0x66, 0x0f, 0x2e, 0xc1); /* ucomisd xmm0, xmm1: reject fractional values. */
    end_float_environment(code);
    jump_on(code, 0x85, code->float_conversion);
    fpn_frame_op(code, 0x89, RAX, target);
}
