/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"

static bool signed_type(FpasTypeId id)
{
    return id >= FPAS_TYPE_INT8 && id <= FPAS_TYPE_INT64;
}

bool fpn_integer_type(FpasTypeId id)
{
    return signed_type(id) || (id >= FPAS_TYPE_UINT8 && id <= FPAS_TYPE_UINT64);
}

void fpn_normalize_integer(FpnCode *code, FpasTypeId id)
{
    switch (id) {
    case FPAS_TYPE_INT8: FPN_EMIT(code, 0x48, 0x0f, 0xbe, 0xc0); break;
    case FPAS_TYPE_INT16: FPN_EMIT(code, 0x48, 0x0f, 0xbf, 0xc0); break;
    case FPAS_TYPE_INT32: FPN_EMIT(code, 0x48, 0x63, 0xc0); break;
    case FPAS_TYPE_UINT8: FPN_EMIT(code, 0x0f, 0xb6, 0xc0); break;
    case FPAS_TYPE_UINT16: FPN_EMIT(code, 0x0f, 0xb7, 0xc0); break;
    case FPAS_TYPE_UINT32: FPN_EMIT(code, 0x89, 0xc0); break;
    default: break;
    }
}

static size_t integer_trap(const FpnCode *code, const FpasFunction *function, bool divisor)
{
    if ((function->flags & FPAS_FUNCTION_RUNTIME) != 0) {
        return code->raw_failure;
    }
    return divisor ? code->integer_zero_divisor : code->overflow;
}

static void check_integer_width(FpnCode *code, const FpasFunction *function, FpasTypeId type)
{
    if (type != FPAS_TYPE_INT64 && type != FPAS_TYPE_UINT64) {
        fpn_mov(code, RCX, RAX);
        fpn_normalize_integer(code, type);
        FPN_EMIT(code, 0x48, 0x39, 0xc8, 0x0f, 0x85); /* cmp rax, rcx; jne overflow */
        fpn_relative(code, FPN_DATA, integer_trap(code, function, false));
    }
}

static void load(FpnCode *code, const FpasFunction *function, unsigned reg, uint32_t index)
{
    fpn_frame_op(code, 0x8b, reg, fpn_slot(function, index));
}

static void save(FpnCode *code, const FpasFunction *function, uint32_t index)
{
    const FpasTypeDescriptor *layout = fpn_type(code, function->register_types[index]);
    if (layout != NULL && layout->kind == FPAS_TYPE_KIND_SUBRANGE) {
        fpn_imm(code, RCX, (uint64_t)layout->as.subrange.low);
        FPN_EMIT(code, 0x48, 0x39, 0xc8, 0x0f, 0x8c); /* cmp rax, rcx; jl overflow */
        fpn_relative(code, FPN_DATA, integer_trap(code, function, false));
        fpn_imm(code, RCX, (uint64_t)layout->as.subrange.high);
        FPN_EMIT(code, 0x48, 0x39, 0xc8, 0x0f, 0x8f); /* cmp rax, rcx; jg overflow */
        fpn_relative(code, FPN_DATA, integer_trap(code, function, false));
    }
    fpn_frame_op(code, 0x89, RAX, fpn_slot(function, index));
}

static bool scalar_operation(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    if ((function->flags & FPAS_FUNCTION_RUNTIME) != 0) {
        return false;
    }
    FpasTypeId type = fpn_storage_type(code, function->register_types[instruction.a]);
    if (!fpn_integer_type(type) && !fpn_runtime_number(type)) {
        return false;
    }
    fpn_imm(code, ARG0, instruction.opcode);
    fpn_imm(code, ARG1, type);
    load(code, function, ARG2, instruction.b);
    if (instruction.opcode == FPAS_OP_NEG || instruction.opcode == FPAS_OP_BIT_NOT) {
        fpn_imm(code, ARG3, 0);
    } else {
        load(code, function, ARG3, instruction.c);
    }
    fpn_call_import(code, FPN_number_op);
    save(code, function, instruction.a);
    return true;
}

/* Emit a checked quotient or remainder of RAX by RCX. */
static void division(FpnCode *code, const FpasFunction *function, bool remainder, bool is_signed)
{
    FPN_EMIT(code, 0x48, 0x85, 0xc9, 0x0f, 0x84); /* test rcx, rcx; je zero divisor */
    fpn_relative(code, FPN_DATA, integer_trap(code, function, true));
    if (!is_signed) {
        FPN_EMIT(code, 0x31, 0xd2, 0x48, 0xf7, 0xf1); /* xor edx, edx; div rcx */
        if (remainder) {
            fpn_mov(code, RAX, RDX);
        }
        return;
    }
    FPN_EMIT(code, 0x48, 0x83, 0xf9, 0xff); /* cmp rcx, -1 */

    if (remainder) {
        /* The remainder by -1 is zero even when IDIV would overflow the quotient. */
        FPN_EMIT(code, 0x75, 4, 0x31, 0xc0, 0xeb, 8); /* jne cqo; xor eax, eax; jmp done */
    } else {
        FPN_EMIT(code, 0x75, 11, 0x48, 0xf7, 0xd8, 0x0f, 0x80); /* jne cqo; neg rax; jo overflow */
        fpn_relative(code, FPN_DATA, integer_trap(code, function, false));
        FPN_EMIT(code, 0xeb, 5); /* jmp done */
    }
    FPN_EMIT(code, 0x48, 0x99, 0x48, 0xf7, 0xf9); /* cqo; idiv rcx */
    if (remainder) {
        fpn_mov(code, RAX, RDX);
    }
}

bool fpn_scalar_arithmetic(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    FpasTypeId type = fpn_storage_type(code, function->register_types[instruction.a]);
    if (!fpn_integer_type(type)) {
        return scalar_operation(code, function, instruction);
    }
    bool is_signed = signed_type(type);
    load(code, function, RAX, instruction.b);
    if (instruction.opcode != FPAS_OP_NEG) {
        load(code, function, RCX, instruction.c);
    }
    switch (instruction.opcode) {
    case FPAS_OP_IDIV: case FPAS_OP_MOD:
        division(code, function, instruction.opcode == FPAS_OP_MOD, is_signed);
        check_integer_width(code, function, type);
        save(code, function, instruction.a);
        return true;
    case FPAS_OP_NEG: FPN_EMIT(code, 0x48, 0xf7, 0xd8); break;
    case FPAS_OP_ADD: FPN_EMIT(code, 0x48, 0x01, 0xc8); break;
    case FPAS_OP_SUB: FPN_EMIT(code, 0x48, 0x29, 0xc8); break;
    case FPAS_OP_MUL:
        if (is_signed) {
            FPN_EMIT(code, 0x48, 0x0f, 0xaf, 0xc1); /* imul rax, rcx */
        } else {
            FPN_EMIT(code, 0x48, 0xf7, 0xe1); /* mul rcx */
        }
        break;
    default: return false;
    }
    FPN_EMIT(code, 0x0f, is_signed ? 0x80 : 0x82); /* jo or jb overflow */
    fpn_relative(code, FPN_DATA, integer_trap(code, function, false));
    check_integer_width(code, function, type);
    save(code, function, instruction.a);
    return true;
}

bool fpn_integer_bits(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    FpasTypeId type = fpn_storage_type(code, function->register_types[instruction.a]);
    if (!fpn_integer_type(type)) {
        return scalar_operation(code, function, instruction);
    }
    bool is_signed = signed_type(type);
    load(code, function, RAX, instruction.b);
    if (instruction.opcode != FPAS_OP_BIT_NOT) {
        load(code, function, RCX, instruction.c);
    }
    switch (instruction.opcode) {
    case FPAS_OP_BIT_AND: FPN_EMIT(code, 0x48, 0x21, 0xc8); break;
    case FPAS_OP_BIT_OR: FPN_EMIT(code, 0x48, 0x09, 0xc8); break;
    case FPAS_OP_BIT_XOR: FPN_EMIT(code, 0x48, 0x31, 0xc8); break;
    case FPAS_OP_BIT_NOT: FPN_EMIT(code, 0x48, 0xf7, 0xd0); break;
    case FPAS_OP_SHL: case FPAS_OP_SHR: {
        unsigned width_index = type - (is_signed ? FPAS_TYPE_INT8 : FPAS_TYPE_UINT8);
        uint8_t width = (uint8_t)(8u << width_index);
        FPN_EMIT(code, 0x48, 0x83, 0xf9, width, 0x0f, 0x83); /* cmp rcx, width; jae overflow */
        fpn_relative(code, FPN_DATA, integer_trap(code, function, false));
        if (is_signed && instruction.opcode == FPAS_OP_SHR) {
            fpn_normalize_integer(code, (FpasTypeId)(FPAS_TYPE_UINT8 + width_index));
        }
        FPN_EMIT(code, 0x48, 0xd3, instruction.opcode == FPAS_OP_SHL ? 0xe0 : 0xe8);
        break;
    }
    default: return false;
    }
    fpn_normalize_integer(code, type);
    save(code, function, instruction.a);
    return true;
}

bool fpn_scalar_compare(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    FpasTypeId id = fpn_storage_type(code, function->register_types[instruction.b]);
    if (fpn_runtime_number(id)) {
        if ((function->flags & FPAS_FUNCTION_RUNTIME) != 0) {
            return false;
        }
        fpn_imm(code, ARG0, id);
        fpn_imm(code, ARG1, instruction.d);
        load(code, function, ARG2, instruction.b);
        load(code, function, ARG3, instruction.c);
        fpn_call_import(code, FPN_number_compare);
        save(code, function, instruction.a);
        return true;
    }
    if (!fpn_integer_type(id) && id != FPAS_TYPE_BOOLEAN && id != FPAS_TYPE_ADDRESS && id != FPAS_TYPE_CHAR &&
        !(instruction.d <= 1 && fpas_c_pointer_type(fpn_type(code, id)))) {
        return false;
    }
    if (id == FPAS_TYPE_ADDRESS && instruction.d > 1) {
        return false;
    }
    static const uint8_t signed_codes[] = {0x94, 0x95, 0x9c, 0x9e, 0x9f, 0x9d};
    static const uint8_t unsigned_codes[] = {0x94, 0x95, 0x92, 0x96, 0x97, 0x93};
    uint8_t condition = (signed_type(id) ? signed_codes : unsigned_codes)[instruction.d];
    load(code, function, RAX, instruction.b);
    load(code, function, RCX, instruction.c);
    FPN_EMIT(code, 0x48, 0x39, 0xc8, 0x0f, condition, 0xc0, 0x0f, 0xb6, 0xc0); /* cmp; setcc; movzx */
    save(code, function, instruction.a);
    return true;
}

bool fpn_scalar_convert(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    FpasTypeId source = fpn_storage_type(code, function->register_types[instruction.b]);
    FpasTypeId target = fpn_storage_type(code, function->register_types[instruction.a]);
    if (source == target || (source == FPAS_TYPE_CHAR && target == FPAS_TYPE_INT64) ||
        (source == FPAS_TYPE_ADDRESS && target == FPAS_TYPE_UINT64) ||
        (source == FPAS_TYPE_UINT64 && target == FPAS_TYPE_ADDRESS)) {
        load(code, function, RAX, instruction.b);
        save(code, function, instruction.a);
        return true;
    }
    if ((source == FPAS_TYPE_INT64 && target == FPAS_TYPE_CHAR) ||
        (source >= FPAS_TYPE_INT8 && source <= FPAS_TYPE_DECIMAL &&
        target >= FPAS_TYPE_INT8 && target <= FPAS_TYPE_DECIMAL &&
        (!fpn_integer_type(source) || !fpn_integer_type(target)))) {
        if ((function->flags & FPAS_FUNCTION_RUNTIME) != 0) {
            return false;
        }
        fpn_imm(code, ARG0, source);
        fpn_imm(code, ARG1, target);
        load(code, function, ARG2, instruction.b);
        fpn_call_import(code, FPN_number_convert);
        save(code, function, instruction.a);
        return true;
    }
    if (!fpn_integer_type(source) || !fpn_integer_type(target)) {
        return false;
    }
    load(code, function, RAX, instruction.b);
    if (signed_type(source) != signed_type(target)) {
        /* Reject negative signed input and unsigned input above INT64_MAX. */
        FPN_EMIT(code, 0x48, 0x85, 0xc0, 0x0f, 0x88); /* test rax, rax; js overflow */
        fpn_relative(code, FPN_DATA, integer_trap(code, function, false));
    }
    check_integer_width(code, function, target);
    save(code, function, instruction.a);
    return true;
}
