/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"
#include "diagnostic_codes.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool runtime_routine(const FpasFunction *function)
{
    return (function->flags & FPAS_FUNCTION_RUNTIME) != 0;
}

/* Ordinary registers sit below the shadow frame. Runtime routines have no shadow frame. */
int32_t fpn_slot(const FpasFunction *function, uint32_t index)
{
    int32_t header = runtime_routine(function) ? 0 : (int32_t)sizeof(FpnFrame);
    return -header - ((int32_t)function->register_count - (int32_t)index) * 8;
}

static void load(FpnCode *code, const FpasFunction *function, unsigned reg, uint32_t index)
{
    fpn_frame_op(code, 0x8b, reg, fpn_slot(function, index));
}

static void save(FpnCode *code, const FpasFunction *function, uint32_t index)
{
    if (index != FPAS_NONE) {
        fpn_frame_op(code, 0x89, RAX, fpn_slot(function, index));
    }
}

static void address(FpnCode *code, const FpasFunction *function, unsigned reg, uint32_t index)
{
    fpn_frame_op(code, 0x8d, reg, fpn_slot(function, index));
}

const FpasTypeDescriptor *fpn_type(const FpnCode *code, FpasTypeId id)
{
    return id < FPAS_FIRST_DESCRIPTOR ? NULL : &code->program->types[id - FPAS_FIRST_DESCRIPTOR];
}

bool fpn_managed_type(const FpnCode *code, FpasTypeId id)
{
    id = fpn_storage_type(code, id);
    const FpasTypeDescriptor *layout = fpn_type(code, id);
    return id == FPAS_TYPE_STRING || fpn_boxed_type(id) || (layout != NULL && !fpas_c_pointer_type(layout));
}

static bool supported_type(const FpnCode *code, FpasTypeId id)
{
    id = fpn_storage_type(code, id);
    if (id <= FPAS_TYPE_CHAR) {
        return true;
    }
    const FpasTypeDescriptor *layout = fpn_type(code, id);
    return fpas_host_resource(layout) || fpas_c_pointer_type(layout) ||
        (layout != NULL && (layout->kind == FPAS_TYPE_KIND_ARRAY ||
        layout->kind == FPAS_TYPE_KIND_DICTIONARY ||
        layout->kind == FPAS_TYPE_KIND_RECORD || layout->kind == FPAS_TYPE_KIND_CALLABLE ||
        layout->kind == FPAS_TYPE_KIND_OPTION || layout->kind == FPAS_TYPE_KIND_RESULT ||
        layout->kind == FPAS_TYPE_KIND_ENUM));
}

static void jump(FpnCode *code, const FpasFunction *function, uint32_t pc)
{
    FPN_EMIT(code, 0xe9);
    fpn_relative(code, FPN_INSTRUCTION, function->first_instruction + pc);
}

static bool emit(FpnCode *code, const FpasFunction *function, FpasInstruction instruction, bool update, bool framed)
{
    uint32_t a = instruction.a, b = instruction.b, c = instruction.c;
    switch (instruction.opcode) {
    case FPAS_OP_LOAD_CONST: {
        FpasConstant constant = code->program->constants[b];
        FpasTypeId storage = fpn_storage_type(code, constant.type);
        if (runtime_routine(function) &&
            (storage == FPAS_TYPE_STRING || fpn_boxed_type(storage) || fpn_word_float(storage))) {
            return false;
        }
        if (storage == FPAS_TYPE_STRING) {
            size_t index = (size_t)constant.value.low;
            fpn_address(code, ARG0, FPN_DATA, code->strings[index]);
            fpn_imm(code, ARG1, code->program->strings[index].length);
            fpn_call_import(code, FPN_string);
        } else if (fpn_boxed_type(storage)) {
            fpn_imm(code, ARG0, storage);
            fpn_imm(code, ARG1, constant.value.low);
            fpn_imm(code, ARG2, constant.value.high);
            fpn_call_import(code, FPN_box_number);
        } else if (storage == FPAS_TYPE_ADDRESS || storage == FPAS_TYPE_CHAR || fpn_integer_type(storage) ||
                   storage == FPAS_TYPE_BOOLEAN || fpn_word_float(storage)) {
            fpn_imm(code, RAX, constant.value.low);
            fpn_normalize_integer(code, storage);
        } else {
            return false;
        }
        save(code, function, a);
        return true;
    }
    case FPAS_OP_ADD: case FPAS_OP_NEG: case FPAS_OP_SUB: case FPAS_OP_MUL: case FPAS_OP_DIV:
        if (fpn_storage_type(code, function->register_types[a]) == FPAS_TYPE_FLOAT64) {
            if (runtime_routine(function)) {
                return false;
            }
            return fpn_float64(code, instruction, fpn_slot(function, a), fpn_slot(function, b),
                               instruction.opcode == FPAS_OP_NEG ? 0 : fpn_slot(function, c));
        }
        return fpn_scalar_arithmetic(code, function, instruction);
    case FPAS_OP_IDIV: case FPAS_OP_MOD:
        return fpn_scalar_arithmetic(code, function, instruction);
    case FPAS_OP_BIT_AND: case FPAS_OP_BIT_OR: case FPAS_OP_BIT_XOR:
    case FPAS_OP_BIT_NOT: case FPAS_OP_SHL: case FPAS_OP_SHR:
        return fpn_integer_bits(code, function, instruction);
    case FPAS_OP_COMPARE: {
        FpasTypeId storage = fpn_storage_type(code, function->register_types[b]);
        if (storage == FPAS_TYPE_FLOAT64) {
            if (runtime_routine(function)) {
                return false;
            }
            return fpn_float64(code, instruction, fpn_slot(function, a), fpn_slot(function, b), fpn_slot(function, c));
        }
        if (runtime_routine(function) && (fpn_runtime_number(storage) || fpn_managed_type(code, storage))) {
            return false;
        }
        if (!fpn_boxed_type(storage) && fpn_managed_type(code, storage)) {
            return fpn_system(code, function, instruction, update);
        }
        return fpn_scalar_compare(code, function, instruction);
    }
    case FPAS_OP_CONVERT:
        if (runtime_routine(function) &&
            (function->register_types[a] == FPAS_TYPE_FLOAT64 || function->register_types[b] == FPAS_TYPE_FLOAT64)) {
            return false;
        }
        if (function->register_types[a] == FPAS_TYPE_FLOAT64 && function->register_types[b] == FPAS_TYPE_INT64) {
            fpn_int64_to_float64(code, fpn_slot(function, a), fpn_slot(function, b));
            return true;
        }
        if (function->register_types[a] == FPAS_TYPE_INT64 && function->register_types[b] == FPAS_TYPE_FLOAT64) {
            fpn_float64_to_int64(code, fpn_slot(function, a), fpn_slot(function, b));
            return true;
        }
        return fpn_scalar_convert(code, function, instruction);
    case FPAS_OP_COPY:
    case FPAS_OP_MOVE_OWNED:
        load(code, function, RAX, b);
        save(code, function, a);
        if (instruction.opcode == FPAS_OP_MOVE_OWNED) {
            fpn_imm(code, RAX, 0);
            save(code, function, b);
        }
        return true;
    case FPAS_OP_CLEAR:
        fpn_imm(code, RAX, 0);
        save(code, function, a);
        return true;
    case FPAS_OP_BOOL_NOT:
        load(code, function, RAX, b);
        FPN_EMIT(code, 0x83, 0xf0, 1);
        save(code, function, a);
        return true;
    case FPAS_OP_MAKE_AGGREGATE: case FPAS_OP_MAKE_VARIANT: case FPAS_OP_MAKE_CLOSURE:
        return fpn_system(code, function, instruction, update);
    case FPAS_OP_APPEND_OWNED:
        address(code, function, ARG0, b);
        address(code, function, ARG1, c);
        fpn_call_import(code, FPN_append_owned);
        save(code, function, a);
        return true;
    case FPAS_OP_GET_FIELD: case FPAS_OP_GET_TAG:
        return fpn_system(code, function, instruction, update);
    case FPAS_OP_JUMP:
        jump(code, function, a);
        return true;
    case FPAS_OP_BRANCH:
        load(code, function, RAX, a);
        FPN_EMIT(code, 0x48, 0x85, 0xc0, 0x0f, 0x85);
        fpn_relative(code, FPN_INSTRUCTION, function->first_instruction + b);
        jump(code, function, c);
        return true;
    case FPAS_OP_GENERATE_PARALLEL: case FPAS_OP_RUN_GRAPH:
        fpn_task_instruction(code, function, instruction);
        return true;
    case FPAS_OP_GLOBAL_GET: case FPAS_OP_GLOBAL_SET:
        fpn_global_instruction(code, function, instruction);
        return true;
    case FPAS_OP_CALL_VALUE:
        load(code, function, ARG0, b);
        fpn_call_import(code, FPN_closure);
        load(code, function, ARG1, b);
        address(code, function, ARG0, instruction.d == 0 ? 0 : c);
        FPN_EMIT(code, 0xff, 0xd0);
        save(code, function, a);
        return true;
    case FPAS_OP_CALL:
        address(code, function, ARG0, instruction.d == 0 ? 0 : c);
        fpn_zero_reg(code, ARG1);
        FPN_EMIT(code, 0xe8);
        fpn_relative(code, FPN_FUNCTION, b);
        save(code, function, a);
        return true;
    case FPAS_OP_CALL_C:
        return fpn_foreign_call(code, function, instruction);
    case FPAS_OP_SSE32:
        return fpn_sse32(code, instruction.d, fpn_slot(function, a), fpn_slot(function, b), fpn_slot(function, c));
    case FPAS_OP_ALLOC: case FPAS_OP_FREE:
    case FPAS_OP_LOAD_U64: case FPAS_OP_STORE_U64:
    case FPAS_OP_LOAD_U8: case FPAS_OP_STORE_U8:
    case FPAS_OP_LOAD_ADDRESS: case FPAS_OP_STORE_ADDRESS:
    case FPAS_OP_ZERO_MEMORY: case FPAS_OP_COPY_MEMORY:
    case FPAS_OP_RUNTIME_SERVICE: case FPAS_OP_STATIC_TEXT: case FPAS_OP_RUNTIME_CALLBACK:
    case FPAS_OP_ATOMIC:
    case FPAS_OP_INVOKE_NATIVE: case FPAS_OP_RUNTIME_STACK: case FPAS_OP_RUNTIME_IMAGE:
        return fpn_raw_memory(code, function, instruction);
    case FPAS_OP_HOST_CALL: case FPAS_OP_ARGUMENTS: case FPAS_OP_LENGTH:
    case FPAS_OP_PLATFORM: case FPAS_OP_EXECUTABLE_PATH: case FPAS_OP_SET_EXIT_CODE:
    case FPAS_OP_STRING_UTF8_BYTES: case FPAS_OP_STRING_HASH: case FPAS_OP_STRING_FROM_UTF8: case FPAS_OP_BYTES_SLICE: case FPAS_OP_OBJECT_BUNDLE:
    case FPAS_OP_DICT_TRY_GET: case FPAS_OP_DICT_REMOVE: case FPAS_OP_ARRAY_SLICE:
    case FPAS_OP_APPEND_ITEM: case FPAS_OP_CONCAT: case FPAS_OP_REPLACE_INDEX: case FPAS_OP_GET_INDEX:
    case FPAS_OP_REPLACE_FIELD: case FPAS_OP_CONTAINS: case FPAS_OP_DICT_KEY_AT:
    case FPAS_OP_STRING_CHR:
    case FPAS_OP_TAKE_FIELD:
    case FPAS_OP_ENUM_ORDINAL:
        return fpn_system(code, function, instruction, update);
    case FPAS_OP_LOCAL_PLACE: case FPAS_OP_GLOBAL_PLACE: case FPAS_OP_FIELD_PLACE:
    case FPAS_OP_INDEX_PLACE: case FPAS_OP_BORROW: case FPAS_OP_LOAD_BORROW:
    case FPAS_OP_STORE_BORROW: case FPAS_OP_END_BORROW:
        return fpn_place_instruction(code, function, instruction);
    case FPAS_OP_RAW_ABORT:
        fpn_call_import(code, FPN_raw_fail);
        FPN_EMIT(code, 0x0f, 0x0b);
        return true;
    case FPAS_OP_RETURN: case FPAS_OP_RETURN_VOID:
        if (!framed) {
            if (instruction.opcode == FPAS_OP_RETURN) {
                load(code, function, RAX, a);
            } else {
                fpn_zero_reg(code, RAX);
            }
            FPN_EMIT(code, 0xc9, 0xc3);
            return true;
        }
        if (instruction.opcode == FPAS_OP_RETURN) {
            load(code, function, ARG0, a);
        } else {
            fpn_zero_reg(code, ARG0);
        }
        fpn_imm(code, ARG1, instruction.opcode == FPAS_OP_RETURN &&
                            fpas_register_role(function, a) == FPAS_ROLE_OWNER);
        fpn_call_import(code, FPN_leave);
        FPN_EMIT(code, 0xc9, 0xc3);
        return true;
    case FPAS_OP_RAISE:
        load(code, function, ARG0, a);
        fpn_imm(code, ARG1, b);
        if (b == FPAS_ASSERTION_FAILURE && function->register_types[a] != FPAS_TYPE_STRING) {
            fpn_address(code, ARG2, FPN_DATA, code->assertion_layouts);
            fpn_imm(code, ARG3, function->register_types[a]);
        } else {
            fpn_zero_reg(code, ARG2);
            fpn_zero_reg(code, ARG3);
        }
        fpn_call_import(code, FPN_raise);
        FPN_EMIT(code, 0x0f, 0x0b);
        return true;
    case FPAS_OP_CLEANUP_PUSH: case FPAS_OP_DROP_OWNER:
        address(code, function, ARG0, a);
        fpn_call_import(code, instruction.opcode == FPAS_OP_CLEANUP_PUSH ? FPN_push : FPN_drop);
        return true;
    case FPAS_OP_CLEANUP_POP:
        fpn_imm(code, ARG0, a);
        fpn_call_import(code, FPN_pop);
        return true;
    default:
        return false;
    }
}

/* A straight-line word calculation has no heap roots, calls or cleanup.
 * Stop at the first return. The frontend can append a missing-return trap. */
static bool word_slot(const FpnCode *code, const FpasFunction *fn, uint32_t slot)
{
    FpasTypeId id = fpn_storage_type(code, fn->register_types[slot]);
    return fpas_register_role(fn, slot) == FPAS_ROLE_VALUE &&
           (fpn_integer_type(id) || id == FPAS_TYPE_BOOLEAN || id == FPAS_TYPE_ADDRESS);
}

static bool word_leaf(const FpnCode *code, const FpasFunction *fn, uint32_t parameters)
{
    if (!code->direct_objects || code->parallel || fn->capture_count)
        return false;
    for (uint32_t i = 0; i < parameters; ++i)
        if (!word_slot(code, fn, i))
            return false;
    for (uint32_t i = 0; i < fn->instruction_count; ++i) {
        const FpasInstruction op = code->program->instructions[fn->first_instruction + i];
        switch (op.opcode) {
        case FPAS_OP_RETURN: case FPAS_OP_RETURN_VOID:
            return true;
        case FPAS_OP_LOAD_CONST: case FPAS_OP_COPY: case FPAS_OP_CONVERT:
        case FPAS_OP_COMPARE: case FPAS_OP_BOOL_NOT: case FPAS_OP_NEG:
        case FPAS_OP_ADD: case FPAS_OP_SUB: case FPAS_OP_MUL:
        case FPAS_OP_BIT_AND: case FPAS_OP_BIT_OR: case FPAS_OP_BIT_XOR:
        case FPAS_OP_BIT_NOT: case FPAS_OP_SHL: case FPAS_OP_SHR:
        case FPAS_OP_LOAD_U8: case FPAS_OP_LOAD_U64: case FPAS_OP_LOAD_ADDRESS:
        case FPAS_OP_STORE_U8: case FPAS_OP_STORE_U64: case FPAS_OP_STORE_ADDRESS:
            if (!word_slot(code, fn, op.a))
                return false;
            break;
        default:
            return false;
        }
    }
    return false;
}

static bool lower_function(FpnCode *code, size_t index, size_t trace_start, uint32_t trace_count)
{
    const FpasFunction *function = &code->program->functions[index];
    const FpasSignature *signature = &code->program->types[function->signature].as.callable;
    FpasString name = code->program->strings[function->name];
    if (function->register_count > (INT32_MAX - sizeof(FpnFrame) - FPAS_RUNTIME_STACK_LIMIT - FPN_FRAME_RESERVE - 15) / 8) {
        fprintf(stderr, "fpas-native: too many registers in %.*s\n", (int)name.length, name.bytes);
        return false;
    }
    if (!supported_type(code, signature->result_type)) {
        fprintf(stderr, "fpas-native: unsupported result type %u in %.*s\n",
                signature->result_type, (int)name.length, name.bytes);
        return false;
    }
    const bool runtime = runtime_routine(function);
    const bool framed = !runtime && (trace_count || !word_leaf(code, function, signature->parameter_count));
    code->lowering_runtime_routine = runtime;
    size_t layout = framed ? fpn_frame_layout(code, function, signature->parameter_count, trace_start, trace_count) : 0;
    for (uint32_t i = 0; i < function->register_count; ++i) {
        FpasTypeId id = function->register_types[i];
        if (!supported_type(code, id)) {
            fprintf(stderr, "fpas-native: unsupported register type %u in %.*s\n", id, (int)name.length, name.bytes);
            return false;
        }
        if (framed) {
            FpasRegisterRole role = fpas_register_role(function, i);
            FPN_EMIT(code, (fpn_managed_type(code, id) || role == FPAS_ROLE_PLACE || role == FPAS_ROLE_BORROW) ? 1 : 0);
        }
    }
    size_t slots = function->register_count;
    bool *local_places = calloc(slots == 0 ? 1 : slots, sizeof(*local_places));
    if (local_places == NULL) {
        return false;
    }
    uint32_t scratch = 0;
    for (uint32_t pc = 0; pc < function->instruction_count; ++pc) {
        FpasInstruction instruction = code->program->instructions[function->first_instruction + pc];
        if (instruction.opcode == FPAS_OP_LOCAL_PLACE) {
            local_places[instruction.b] = true;
        }
        if (instruction.opcode == FPAS_OP_RUNTIME_STACK) {
            if (instruction.b > (uint32_t)INT32_MAX || scratch > (uint32_t)INT32_MAX - instruction.b) {
                fprintf(stderr, "fpas-native: runtime stack overflow in %.*s\n", (int)name.length, name.bytes);
                free(local_places);
                return false;
            }
            scratch += instruction.b;
        }
    }
    uint64_t base_frame = (uint64_t)(-(int64_t)fpn_slot(function, 0));
    if (base_frame + (uint64_t)scratch + (uint64_t)FPN_FRAME_RESERVE + 15u > (uint64_t)INT32_MAX) {
        fprintf(stderr, "fpas-native: frame size overflow in %.*s\n", (int)name.length, name.bytes);
        free(local_places);
        return false;
    }
    bool *updates = NULL;
    if (code->direct_objects && framed &&
        !fpn_array_updates(code, function, signature->parameter_count + function->capture_count, &updates)) {
        free(local_places);
        return false;
    }
    code->functions[index] = code->file.length;
    FPN_EMIT(code, 0x55, 0x48, 0x89, 0xe5);
    fpn_reserve_frame(code, function, scratch);
    if (!framed) {
        fpn_runtime_copy_arguments(code, function, signature->parameter_count);
    } else {
#ifdef FPN_TARGET_ABI_WIN64
    fpn_stack_op(code, 0x89, RDX, 32);
    fpn_mov(code, R9, RCX);
    fpn_frame_op(code, 0x8d, RCX, -(int32_t)sizeof(FpnFrame));
    address(code, function, RDX, 0);
    fpn_address(code, R8, FPN_DATA, layout);
#else
    fpn_mov(code, RCX, RDI);
    fpn_mov(code, R8, RSI);
    fpn_frame_op(code, 0x8d, RDI, -(int32_t)sizeof(FpnFrame));
    address(code, function, RSI, 0);
    fpn_address(code, RDX, FPN_DATA, layout);
#endif
    fpn_call_import(code, FPN_enter);
    }
    for (uint32_t pc = 0; pc < function->instruction_count; ++pc) {
        size_t location = function->first_instruction + pc;
        FpasInstruction instruction = code->program->instructions[location];
        code->instructions[location] = code->file.length;
        if (framed && trace_count != 0) {
            fpn_trace_instruction(code, pc);
        }
        if (framed && code->parallel && ((instruction.opcode == FPAS_OP_JUMP && instruction.a <= pc) ||
            (instruction.opcode == FPAS_OP_BRANCH && (instruction.b <= pc || instruction.c <= pc)))) {
            fpn_call_import(code, FPN_poll);
        }
        fpn_check_access(code, function, instruction, local_places);
        if (!emit(code, function, instruction, updates && updates[pc], framed)) {
            fprintf(stderr, "fpas-native: unsupported %s in %.*s at instruction %u\n",
                    fpas_operation_info(instruction.opcode)->name, (int)name.length, name.bytes, pc);
            free(updates);
            free(local_places);
            return false;
        }
    }
    free(updates);
    free(local_places);
    code->lowering_runtime_routine = false;
    return !code->file.failed;
}

static size_t error_stub(FpnCode *code, const char *message)
{
    size_t text = fpn_append(&code->file, message, strlen(message) + 1);
    size_t stub = code->file.length;
    fpn_address(code, ARG0, FPN_DATA, text);
    fpn_call_import(code, FPN_error);
    FPN_EMIT(code, 0x0f, 0x0b);
    return stub;
}

bool fpn_generate(FpnCode *code)
{
    for (size_t slot = 0; slot < FPN_IMPORT_COUNT; ++slot) {
        code->runtime_entries[slot] = SIZE_MAX;
    }
    for (size_t entry = 0; entry <= FPAS_RUNTIME_ENTRY_MAX; ++entry) {
        code->runtime_hooks[entry] = SIZE_MAX;
    }
    size_t functions = code->program->function_count;
    size_t string_count = code->program->string_count;
    size_t instruction_count = code->program->instruction_count;
    code->strings = string_count ? calloc(string_count, sizeof(*code->strings)) : NULL;
    code->functions = functions ? calloc(functions, sizeof(*code->functions)) : NULL;
    code->instructions = instruction_count ? calloc(instruction_count, sizeof(*code->instructions)) : NULL;
    if ((string_count && code->strings == NULL) ||
        (functions && code->functions == NULL) ||
        (instruction_count && code->instructions == NULL)) {
        return false;
    }
    bool *reachable = fpn_reachable(code, functions);
    if (reachable == NULL) {
        fputs("fpas-native: cannot allocate routine reachability analysis\n", stderr);
        return false;
    }
    fpn_append(&code->file, NULL, FPN_CODE);
#ifdef FPN_TARGET_OS_WINDOWS
    /* Keep RSP 16-byte aligned with 32 bytes of shadow space for startup calls. */
    FPN_EMIT(code, 0x48, 0x83, 0xec, 0x28);
    fpn_call_import(code, FPN_windows_cookie_init);
    fpn_call_import(code, FPN_windows_cpu_init);
#endif
    if (!fpn_bind_runtime_hooks(code)) {
        free(reachable);
        return false;
    }
#ifdef FPN_TARGET_OS_WINDOWS
    fpn_zero_reg(code, ARG0);
    fpn_zero_reg(code, ARG1);
#else
    FPN_EMIT(code, 0x48, 0x8b, 0x3c, 0x24, 0x48, 0x8d, 0x74, 0x24, 0x08); /* Load argc and argv. */
#endif
    fpn_call_import(code, FPN_start);
    if (code->program->debug) {
        fpn_call_import(code, FPN_debug_start);
    }
    /* Set MXCSR to nearest-even with masked exceptions and gradual underflow. */
    FPN_EMIT(code, 0x68, 0x80, 0x1f, 0, 0); /* push 0x1f80 */
    FPN_EMIT(code, 0x0f, 0xae, 0x14, 0x24, 0x58); /* ldmxcsr [rsp]; pop rax */
    fpn_emit_global_start(code);
    fpn_zero_reg(code, ARG0);
    fpn_zero_reg(code, ARG1);
    FPN_EMIT(code, 0xe8);
    fpn_relative(code, FPN_FUNCTION, code->program->entry);
    fpn_mov(code, ARG0, RAX);
    fpn_call_import(code, FPN_finish);
    FPN_EMIT(code, 0x0f, 0x0b);
    code->overflow = error_stub(code, FPAS_DIAG_NUMERIC_FAILURE ": Integer overflow");
    code->integer_zero_divisor = error_stub(code, FPAS_DIAG_NUMERIC_FAILURE ": Integer division by zero");
    code->float_overflow = error_stub(code, FPAS_DIAG_NUMERIC_FAILURE ": Float64 result is out of range");
    code->float_zero_divisor = error_stub(code, FPAS_DIAG_NUMERIC_FAILURE ": Float64 division by zero");
    code->float_conversion = error_stub(code, FPAS_DIAG_NUMERIC_FAILURE ": Float64 value cannot be represented as Int64");
    code->atomic_address = error_stub(code, FPAS_DIAG_NUMERIC_FAILURE ": Invalid atomic address or alignment");
    code->raw_failure = fpn_raw_failure_stub(code);
    if (code->program->global_count != 0) {
        code->global_uninitialized = error_stub(code, "Access to an uninitialized global");
        if (code->parallel) {
            code->global_concurrent = error_stub(code, "Concurrent task cannot access a mutable global");
        }
    }
    for (size_t i = 0; i < code->program->string_count; ++i) {
        FpasString string = code->program->strings[i];
        code->strings[i] = fpn_append(&code->file, string.bytes, string.length);
        FPN_EMIT(code, 0);
    }
    if (!fpn_foreign_libraries(code) || !fpn_graph_descriptors(code) || !fpn_assertion_layouts(code, reachable)) {
        free(reachable);
        return false;
    }
    size_t trace_end = 0;
    for (size_t i = 0; i < functions; ++i) {
        size_t trace_start = trace_end;
        while (trace_end < code->program->trace_count && code->program->trace[trace_end].function == i) {
            ++trace_end;
        }
        if (reachable[i] && !lower_function(code, i, trace_start, (uint32_t)(trace_end - trace_start))) {
            free(reachable);
            return false;
        }
    }
    free(reachable);
    return fpn_emit_runtime_entries(code);
}
