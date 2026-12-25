/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"

#include <stdlib.h>

bool fpn_foreign_libraries(FpnCode *code)
{
    size_t count = code->program->c_library_count;
    if (count == 0) {
        return true;
    }
    code->libraries = calloc(count, sizeof(*code->libraries));
    if (code->libraries == NULL) {
        return false;
    }
    const uint32_t target_os = (uint32_t)FPN_TARGET_OS_ID;
    for (size_t i = 0; i < count; ++i) {
        const FpasCLibrary *library = &code->program->c_libraries[i];
        code->libraries[i] = code->file.length;
        for (size_t j = 0; j < library->file_count; ++j) {
            if (library->files[j].os == target_os) {
                FpasString name = code->program->strings[library->files[j].file];
                fpn_append(&code->file, name.bytes, name.length);
                FPN_EMIT(code, 0);
            }
        }
        FPN_EMIT(code, 0);
    }
    return !code->file.failed;
}

static bool float_type(FpasTypeId type)
{
    return type == FPAS_TYPE_FLOAT32 || type == FPAS_TYPE_FLOAT64;
}

static bool optional_pointer(const FpnCode *code, FpasTypeId type)
{
    return fpas_c_option_pointer_type(code->program->types, code->program->type_count, type);
}

static void vector_arg(FpnCode *code, unsigned reg, uint32_t slot)
{
    FPN_EMIT(code, 0xf3, 0x0f, 0x7e, (uint8_t)(0x84 | reg << 3), 0x24); /* movq xmm, [rsp + disp32] */
    uint32_t displacement = slot * 8;
    fpn_append(&code->file, &displacement, sizeof(displacement));
}

static void marshal_argument(FpnCode *code, const FpasFunction *function, FpasTypeId type,
                             uint32_t source_reg, uint32_t slot)
{
    int32_t source = fpn_slot(function, source_reg);
    if (type == FPAS_TYPE_STRING) {
        fpn_frame_op(code, 0x8b, ARG0, source);
        fpn_call_import(code, FPN_cstr);
    } else if (type == FPAS_TYPE_FLOAT32) {
        fpn_frame_op(code, 0x8b, ARG0, source);
        fpn_call_import(code, FPN_c_float_argument);
    } else if (optional_pointer(code, type)) {
        fpn_frame_op(code, 0x8b, ARG0, source);
        fpn_call_import(code, FPN_c_pointer_argument);
    } else {
        fpn_frame_op(code, 0x8b, RAX, source);
    }
    fpn_stack_op(code, 0x89, RAX, slot * 8);
}

static void marshal_result(FpnCode *code, FpasTypeId type)
{
    if (float_type(type)) {
        /* Move the float bits from xmm0 to the second argument register. */
        if (type == FPAS_TYPE_FLOAT32) {
            FPN_EMIT(code, 0x66, 0x0f, 0x7e, (uint8_t)(0xc0 | ARG1));
        } else {
            FPN_EMIT(code, 0x66, 0x48, 0x0f, 0x7e, (uint8_t)(0xc0 | ARG1));
        }
        fpn_imm(code, ARG0, type);
        fpn_call_import(code, FPN_foreign_float);
        return;
    }
    const bool optional = optional_pointer(code, type);
    if (optional || fpas_c_pointer_type(fpn_type(code, type))) {
        fpn_mov(code, ARG0, RAX);
        fpn_imm(code, ARG1, optional);
        fpn_call_import(code, FPN_c_pointer_result);
    } else {
        fpn_normalize_integer(code, type);
    }
}

/* Load the address for this import. Resolve and publish it on the first call. */
static void load_symbol(FpnCode *code, uint32_t index, const FpasCImport *import)
{
    if (import->worker_math && code->parallel && !code->requires_serial_tasks && !code->program->debug) {
        size_t symbol;
        if (!fpn_platform_symbol(code, index, &symbol)) {
            code->file.failed = true;
            return;
        }
        FPN_EMIT(code, 0x48, 0x8b, 0x05); /* mov rax, [rip + slot] */
        fpn_relative(code, FPN_PLATFORM_SYMBOL, symbol);
        return;
    }
    code->symbol_cache_count = code->program->c_import_count;
    FPN_EMIT(code, 0x48, 0x8b, 0x05); /* mov rax, [rip + slot] */
    fpn_relative(code, FPN_SYMBOL_CACHE, index);
    FPN_EMIT(code, 0x48, 0x85, 0xc0, 0x75); /* test rax, rax; jnz ready */
    size_t skip = fpn_append(&code->file, NULL, 1);
    fpn_address(code, ARG0, FPN_DATA, code->libraries[import->library]);
    fpn_address(code, ARG1, FPN_DATA, code->strings[import->symbol]);
    fpn_call_import(code, FPN_symbol);
    FPN_EMIT(code, 0x48, 0x89, 0x05); /* mov [rip + slot], rax */
    fpn_relative(code, FPN_SYMBOL_CACHE, index);
    if (!code->file.failed) {
        size_t distance = code->file.length - skip - 1;
        if (distance > INT8_MAX) {
            code->file.failed = true;
        } else {
            code->file.data[skip] = (uint8_t)distance;
        }
    }
}

bool fpn_foreign_call(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    if ((function->flags & FPAS_FUNCTION_RUNTIME) != 0) {
        return fpn_raw_call(code, function, instruction);
    }
    const FpasCImport *import = &code->program->c_imports[instruction.b];
    const FpasSignature *signature = &code->program->types[import->signature].as.callable;
    if (instruction.d > function->register_count) {
        return false;
    }
    for (uint32_t i = 0; i < instruction.d; ++i) {
        FpasTypeId type = signature->parameter_types[i];
        if (!float_type(type) && type != FPAS_TYPE_STRING && !fpn_integer_type(type) &&
            !fpas_c_pointer_type(fpn_type(code, type)) && !optional_pointer(code, type)) {
            return false;
        }
    }

#ifdef FPN_TARGET_ABI_WIN64
    static const unsigned win_registers[] = {RCX, RDX, R8, R9};
    uint32_t reg_count = instruction.d < 4 ? instruction.d : 4;
    uint32_t spilled = instruction.d > 4 ? instruction.d - 4 : 0;
    /* Slots 0..3 are the 32-byte shadow space; slots 4.. hold spilled args, register temps, and entry. */
    uint32_t reg_base = 4 + spilled;
    uint32_t entry = reg_base + reg_count;
    uint32_t frame = ((entry + 1) * 8 + 15u) & ~15u;
    fpn_reserve_stack(code, frame);
    load_symbol(code, instruction.b, import);
    fpn_stack_op(code, 0x89, RAX, entry * 8);

    for (uint32_t i = 0; i < instruction.d; ++i) {
        uint32_t slot = i < 4 ? reg_base + i : i;
        marshal_argument(code, function, signature->parameter_types[i], instruction.c + i, slot);
    }
    for (uint32_t i = 0; i < reg_count; ++i) {
        if (float_type(signature->parameter_types[i])) {
            vector_arg(code, i, reg_base + i);
        } else {
            fpn_stack_op(code, 0x8b, win_registers[i], (reg_base + i) * 8);
        }
    }
    fpn_stack_op(code, 0x8b, RAX, entry * 8);
    FPN_EMIT(code, 0xff, 0xd0);
    FPN_EMIT(code, 0x48, 0x81, 0xc4); /* add rsp, frame */
    fpn_append(&code->file, &frame, sizeof(frame));
#else
    static const unsigned argument_registers[] = {RDI, RSI, RDX, RCX, R8, R9};
    enum { GENERAL_REGISTERS = 6, VECTOR_REGISTERS = 8 };
    unsigned general = 0, vector = 0, spilled = 0;
    for (uint32_t i = 0; i < instruction.d; ++i) {
        if (float_type(signature->parameter_types[i])) {
            if (vector < VECTOR_REGISTERS) {
                ++vector;
            } else {
                ++spilled;
            }
        } else if (general < GENERAL_REGISTERS) {
            ++general;
        } else {
            ++spilled;
        }
    }
    /* Spilled arguments occupy the bottom of the frame in declaration order. */
    uint32_t entry = spilled + general + vector;
    uint32_t frame = ((entry + 1) * 8 + 15u) & ~15u;
    fpn_reserve_stack(code, frame);
    load_symbol(code, instruction.b, import);
    fpn_stack_op(code, 0x89, RAX, entry * 8);

    unsigned next_general = 0, next_vector = 0, next_spill = 0;
    for (uint32_t i = 0; i < instruction.d; ++i) {
        FpasTypeId type = signature->parameter_types[i];
        uint32_t slot = float_type(type) ?
            (next_vector < vector ? spilled + general + next_vector++ : next_spill++) :
            (next_general < general ? spilled + next_general++ : next_spill++);
        marshal_argument(code, function, type, instruction.c + i, slot);
    }
    for (unsigned i = 0; i < general; ++i) {
        fpn_stack_op(code, 0x8b, argument_registers[i], (spilled + i) * 8);
    }
    for (unsigned i = 0; i < vector; ++i) {
        vector_arg(code, i, spilled + general + i);
    }
    fpn_stack_op(code, 0x8b, RAX, entry * 8);
    FPN_EMIT(code, 0xff, 0xd0);
    FPN_EMIT(code, 0x48, 0x81, 0xc4); /* add rsp, frame */
    fpn_append(&code->file, &frame, sizeof(frame));
#endif
    if (instruction.a != FPAS_NONE) {
        marshal_result(code, signature->result_type);
        fpn_frame_op(code, 0x89, RAX, fpn_slot(function, instruction.a));
    }
    return true;
}
