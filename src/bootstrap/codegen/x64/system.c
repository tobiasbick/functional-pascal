/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"
#include "support/host/catalog.h"

static const FpasTypeDescriptor *reg_type(const FpnCode *code, const FpasFunction *function, uint32_t index)
{
    return fpn_type(code, function->register_types[index]);
}

static void load(FpnCode *code, const FpasFunction *function, unsigned reg, uint32_t index)
{
    fpn_frame_op(code, 0x8b, reg, fpn_slot(function, index));
}

static void selector(FpnCode *code, const FpasFunction *function, FpasInstruction op, unsigned reg, uint64_t fallback)
{
    FpasTypeId type = fpn_comparison_root(code, function, op);
    if (type == FPAS_NONE) {
        fpn_imm(code, reg, fallback);
    } else {
        fpn_address(code, reg, FPN_DATA, code->comparison_layouts + 8 * (size_t)(type - FPAS_FIRST_DESCRIPTOR));
    }
}

static bool host(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    FpasHostOperation operation = fpas_host_import_operation(code->program, instruction.b);
    if (operation == FPAS_HOST_UNKNOWN) {
        return false;
    }
    bool reference = false;
    if (instruction.a != FPAS_NONE) {
        const FpasTypeDescriptor *result = reg_type(code, function, instruction.a);
        FpasTypeId payload = fpas_slot_type(result, 0, 0);
        reference = fpn_managed_type(code, payload);
    }
    fpn_imm(code, ARG0, operation);
    if (instruction.d == 0) {
        fpn_imm(code, ARG1, 0);
    } else {
        fpn_frame_op(code, 0x8d, ARG1, fpn_slot(function, instruction.c));
    }
    fpn_imm(code, ARG2, reference);
    fpn_call_import(code, FPN_host_call);
    return true;
}

enum { MASK_BITS = 64 };

/* A wide mask uses a zeroed, read-only bitmap after a jump. Record the image
 * offset, not a pointer into the growing output buffer. Zero is the empty mask. */
static uint64_t mark_field(FpnCode *code, uint64_t mask, uint32_t count, uint32_t field)
{
    if (count <= MASK_BITS)
        return mask | (UINT64_C(1) << field);
    if (mask == 0) {
        uint32_t bytes = (count - 1) / 8 + 1;
        FPN_EMIT(code, 0xe9);
        fpn_append(&code->file, &bytes, sizeof(bytes));
        mask = fpn_append(&code->file, NULL, bytes);
    }
    if (!code->file.failed)
        code->file.data[mask + field / 8] |= (uint8_t)(1u << (field % 8));
    return mask;
}

static void field_mask(FpnCode *code, unsigned reg, uint64_t mask, uint32_t count)
{
    if (count > MASK_BITS && mask != 0)
        fpn_address(code, reg, FPN_DATA, mask);
    else
        fpn_imm(code, reg, mask);
}

static bool make_object(FpnCode *code, const FpasFunction *function, FpasInstruction instruction)
{
    const FpasTypeDescriptor *layout = fpn_type(code, function->register_types[instruction.a]);
    uint32_t begin = instruction.c, count = instruction.d, tag = 0;
    uint32_t kind = FPN_VARIANT, routine = FPAS_NONE;
    if (instruction.opcode == FPAS_OP_MAKE_CLOSURE) {
        kind = FPN_CLOSURE;
        routine = instruction.b;
    } else if (instruction.opcode == FPAS_OP_MAKE_AGGREGATE) {
        begin = instruction.b;
        count = instruction.c;
        if (layout->kind == FPAS_TYPE_KIND_RECORD) {
            kind = FPN_RECORD;
            if (layout->as.record.release_index != 0) {
                routine = layout->as.record.release_index - 1;
            }
        } else if (layout->kind == FPAS_TYPE_KIND_ARRAY) {
            kind = fpn_managed_type(code, layout->as.element) ? FPN_REFERENCE_ARRAY : FPN_ARRAY;
        } else if (layout->kind == FPAS_TYPE_KIND_DICTIONARY && fpn_comparable(code, layout->as.pair.first)) {
            kind = FPN_DICT;
            FpasTypeId key = fpn_storage_type(code, layout->as.pair.first);
            tag = (fpn_managed_type(code, layout->as.pair.first) ? 1u : 0u) |
                  (fpn_managed_type(code, layout->as.pair.second) ? 2u : 0u) |
                  (fpn_word_float(key) ? (uint32_t)key << FPN_DICT_KEY_SHIFT : 0u);
        } else {
            return false;
        }
    } else {
        tag = instruction.b;
    }
    if (instruction.opcode == FPAS_OP_MAKE_VARIANT && fpas_fieldless_enum(layout)) {
        fpn_imm(code, ARG0, tag);
        fpn_imm(code, ARG1, (uint64_t)layout->as.sum.variants[tag].ordinal);
        fpn_call_import(code, FPN_enum_value);
        return true;
    }
    bool owned = fpas_register_role(function, instruction.a) == FPAS_ROLE_OWNER;
    bool packed = kind != FPN_ARRAY && kind != FPN_REFERENCE_ARRAY && kind != FPN_DICT;
    uint64_t roots = 0, owners = 0;
    for (uint32_t i = 0; i < count; ++i) {
        FpasRegisterRole role = fpas_register_role(function, begin + i);
        if (role != FPAS_ROLE_VALUE && !(owned && role == FPAS_ROLE_OWNER)) {
            return false;
        }
        if (packed && fpn_managed_type(code, function->register_types[begin + i]))
            roots = mark_field(code, roots, count, i);
        if (packed && role == FPAS_ROLE_OWNER)
            owners = mark_field(code, owners, count, i);
    }
    fpn_imm(code, ARG0, kind);
    fpn_imm(code, ARG1, count);
    fpn_frame_op(code, 0x8d, ARG2, fpn_slot(function, count == 0 ? 0 : begin));
    if (kind == FPN_ARRAY || kind == FPN_REFERENCE_ARRAY) {
        FpasTypeId id = fpn_storage_type(code, layout->as.element);
        if (id == FPAS_TYPE_BOOLEAN || id == FPAS_TYPE_CHAR || id == FPAS_TYPE_FLOAT16 || id == FPAS_TYPE_FLOAT32 ||
            (id >= FPAS_TYPE_INT8 && id <= FPAS_TYPE_INT32) || (id >= FPAS_TYPE_UINT8 && id <= FPAS_TYPE_UINT32))
            roots = id;
    }
    if (packed)
        field_mask(code, ARG3, roots, count);
    else
        selector(code, function, instruction, ARG3, roots);
#ifdef FPN_TARGET_ABI_WIN64
    if (routine == FPAS_NONE) {
        fpn_imm(code, RAX, 0);
    } else {
        fpn_address(code, RAX, FPN_FUNCTION, routine);
    }
    fpn_stack_op(code, 0x89, RAX, 32);
    fpn_imm(code, RAX, tag | (owned ? FPN_OWNED_SHAPE : 0));
    fpn_stack_op(code, 0x89, RAX, 40);
    field_mask(code, RAX, owners, count);
    fpn_stack_op(code, 0x89, RAX, 48);
    fpn_call_import(code, FPN_make);
#else
    if (routine == FPAS_NONE) {
        fpn_imm(code, R8, 0);
    } else {
        fpn_address(code, R8, FPN_FUNCTION, routine);
    }
    fpn_imm(code, R9, tag | (owned ? FPN_OWNED_SHAPE : 0));
    /* The ownership mask is the seventh SysV argument. Keep RSP aligned. */
    field_mask(code, RAX, owners, count);
    FPN_EMIT(code, 0x48, 0x83, 0xec, 0x10, 0x48, 0x89, 0x04, 0x24);
    fpn_call_import(code, FPN_make);
    FPN_EMIT(code, 0x48, 0x83, 0xc4, 0x10);
#endif
    return true;
}

bool fpn_system(FpnCode *code, const FpasFunction *function, FpasInstruction instruction, bool update)
{
    uint32_t a = instruction.a, b = instruction.b, c = instruction.c;
    switch (instruction.opcode) {
    case FPAS_OP_MAKE_AGGREGATE: case FPAS_OP_MAKE_VARIANT: case FPAS_OP_MAKE_CLOSURE:
        if (!make_object(code, function, instruction)) {
            return false;
        }
        break;
    case FPAS_OP_HOST_CALL:
        if (!host(code, function, instruction)) {
            return false;
        }
        break;
    case FPAS_OP_ARGUMENTS:
        fpn_call_import(code, FPN_arguments);
        break;
    case FPAS_OP_PLATFORM:
        fpn_call_import(code, FPN_platform);
        break;
    case FPAS_OP_EXECUTABLE_PATH:
        fpn_call_import(code, FPN_executable_path);
        break;
    case FPAS_OP_SET_EXIT_CODE:
        load(code, function, ARG0, a);
        fpn_call_import(code, FPN_set_exit_code);
        return true;
    case FPAS_OP_LENGTH: {
        const FpasTypeDescriptor *layout = reg_type(code, function, b);
        if (function->register_types[b] != FPAS_TYPE_STRING &&
            (layout == NULL || (layout->kind != FPAS_TYPE_KIND_ARRAY && layout->kind != FPAS_TYPE_KIND_DICTIONARY))) {
            return false;
        }
        load(code, function, ARG0, b);
        if (layout && layout->kind == FPAS_TYPE_KIND_ARRAY)
            fpn_read_object(code, FPN_length, FPAS_TYPE_UINT64);
        else
            fpn_call_import(code, FPN_length);
        break;
    }
    case FPAS_OP_STRING_UTF8_BYTES:
        load(code, function, ARG0, b);
        fpn_call_import(code, FPN_utf8_bytes);
        break;
    case FPAS_OP_STRING_HASH:
        load(code, function, ARG0, b);
        fpn_call_import(code, FPN_string_hash);
        break;
    case FPAS_OP_STRING_FROM_UTF8:
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        load(code, function, ARG2, instruction.d);
        fpn_imm(code, ARG3, function->register_types[a] == FPAS_TYPE_STRING ? 0 : 1);
        fpn_call_import(code, FPN_string_from_utf8);
        break;
    case FPAS_OP_STRING_CHR:
        load(code, function, ARG0, b);
        fpn_call_import(code, FPN_string_chr);
        break;
    case FPAS_OP_OBJECT_BUNDLE:
        code->includes_objects = true;
        fpn_address(code, RAX, FPN_OBJECT_BUNDLE, 0);
        break;
    case FPAS_OP_BYTES_SLICE: case FPAS_OP_ARRAY_SLICE:
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        load(code, function, ARG2, instruction.d);
        fpn_call_import(code, instruction.opcode == FPAS_OP_BYTES_SLICE ? FPN_bytes_slice : FPN_array_slice);
        break;
    case FPAS_OP_DICT_TRY_GET: case FPAS_OP_DICT_REMOVE:
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        fpn_call_import(code, instruction.opcode == FPAS_OP_DICT_TRY_GET ? FPN_dict_try_get : FPN_dict_remove);
        break;
    case FPAS_OP_APPEND_ITEM:
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        fpn_imm(code, ARG2, 1);
        fpn_call_import(code, FPN_array_append_one);
        break;
    case FPAS_OP_CONCAT:
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        fpn_call_import(code, function->register_types[a] == FPAS_TYPE_STRING ? FPN_join : FPN_array_join);
        break;
    case FPAS_OP_COMPARE: {
        FpasTypeId type = fpn_storage_type(code, function->register_types[b]);
        const FpasTypeDescriptor *layout = fpn_type(code, type);
        bool ordered = type == FPAS_TYPE_STRING || fpas_fieldless_enum(layout);
        if (!fpn_comparable(code, type) || (instruction.d > 1 && !ordered)) {
            return false;
        }
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        fpn_imm(code, ARG2, instruction.d);
        selector(code, function, instruction, ARG3, fpn_float_array(code, layout) ? 2 : ordered);
        fpn_call_import(code, FPN_compare_values);
        FPN_EMIT(code, 0x0f, 0xb6, 0xc0); /* movzx eax, al */
        break;
    }
    case FPAS_OP_GET_TAG:
        load(code, function, ARG0, b);
        fpn_read_object(code, FPN_tag, FPAS_TYPE_UINT64);
        break;
    case FPAS_OP_ENUM_ORDINAL: case FPAS_OP_GET_FIELD:
        load(code, function, ARG0, b);
        fpn_imm(code, ARG1, instruction.opcode == FPAS_OP_GET_FIELD ? c : 0);
        fpn_read_object(code, FPN_get, FPAS_TYPE_UINT64);
        break;
    case FPAS_OP_CONTAINS: {
        const FpasTypeDescriptor *layout = fpn_type(code, fpn_storage_type(code, function->register_types[b]));
        bool float_element = layout != NULL && layout->kind == FPAS_TYPE_KIND_ARRAY &&
                             fpn_storage_type(code, function->register_types[c]) == FPAS_TYPE_FLOAT64;
        if (!fpn_comparable(code, function->register_types[c])) {
            return false;
        }
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        selector(code, function, instruction, ARG2, float_element);
        fpn_call_import(code, FPN_contains);
        FPN_EMIT(code, 0x0f, 0xb6, 0xc0); /* movzx eax, al */
        break;
    }
    case FPAS_OP_DICT_KEY_AT:
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        fpn_call_import(code, FPN_dict_key);
        break;
    case FPAS_OP_GET_INDEX: case FPAS_OP_REPLACE_INDEX: {
        bool replace = instruction.opcode == FPAS_OP_REPLACE_INDEX;
        const FpasTypeDescriptor *layout = reg_type(code, function, b);
        FpnImport import;
        if (function->register_types[b] == FPAS_TYPE_STRING && !replace) {
            import = FPN_string_at;
        } else if (layout != NULL && layout->kind == FPAS_TYPE_KIND_ARRAY) {
            import = !replace ? FPN_get : update ? FPN_array_update : FPN_array_replace;
        } else if (layout != NULL && layout->kind == FPAS_TYPE_KIND_DICTIONARY &&
                   fpn_comparable(code, layout->as.pair.first)) {
            import = replace ? FPN_dict_replace : FPN_dict_get;
        } else {
            return false;
        }
        load(code, function, ARG0, b);
        load(code, function, ARG1, c);
        if (replace) {
            load(code, function, ARG2, instruction.d);
        }
        if (import == FPN_get)
            fpn_read_object(code, import, fpn_storage_type(code, layout->as.element));
        else
            fpn_call_import(code, import);
        break;
    }
    case FPAS_OP_REPLACE_FIELD:
        load(code, function, ARG0, b);
        fpn_imm(code, ARG1, c);
        load(code, function, ARG2, instruction.d);
        fpn_call_import(code, FPN_field_replace);
        break;
    case FPAS_OP_TAKE_FIELD:
        load(code, function, ARG0, b);
        fpn_imm(code, ARG1, c);
        fpn_call_import(code, FPN_take);
        break;
    default:
        return false;
    }
    if (a != FPAS_NONE) {
        fpn_frame_op(code, 0x89, RAX, fpn_slot(function, a));
    }
    return true;
}
