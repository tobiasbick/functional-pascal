/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "program.h"

#include <string.h>

_Static_assert(FPAS_TYPE_CHAR + 1 == FPAS_FIRST_DESCRIPTOR, "char precedes type descriptors");

bool fpas_string_equals(FpasString left, FpasString right)
{
    return left.length == right.length &&
           (left.length == 0 || (left.bytes && right.bytes &&
                                 memcmp(left.bytes, right.bytes, left.length) == 0));
}

bool fpas_string_equals_cstr(FpasString text, const char *expected)
{
    return text.bytes && expected &&
           fpas_string_equals(text, (FpasString){.bytes = expected, .length = strlen(expected)});
}

const FpasOperationInfo *fpas_operation_info(uint16_t opcode)
{
    static const FpasOperationInfo operations[] = {
        [FPAS_OP_LOAD_CONST] = {"LOAD_CONST", {"destination", "constant"}, 2, 1},
        [FPAS_OP_ADD] = {"ADD", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_RETURN] = {"RETURN", {"result"}, 1, 1},
        [FPAS_OP_COPY] = {"COPY", {"destination", "value"}, 2, 3},
        [FPAS_OP_RETURN_VOID] = {"RETURN_VOID", {NULL}, 0, 0},
        [FPAS_OP_JUMP] = {"JUMP", {"target"}, 1, 0},
        [FPAS_OP_BRANCH] = {"BRANCH", {"condition", "trueTarget", "falseTarget"}, 3, 1},
        [FPAS_OP_CALL] = {"CALL", {"destination", "function", "argumentBase", "count"}, 4, 5},
        [FPAS_OP_CALL_VALUE] = {"CALL_VALUE", {"destination", "callable", "argumentBase", "count"}, 4, 7},
        [FPAS_OP_HOST_CALL] = {"HOST_CALL", {"destination", "import", "argumentBase", "count"}, 4, 5},
        [FPAS_OP_CLEAR] = {"CLEAR", {"register"}, 1, 1},
        [FPAS_OP_NEG] = {"NEG", {"destination", "value"}, 2, 3},
        [FPAS_OP_SUB] = {"SUB", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_MUL] = {"MUL", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_DIV] = {"DIV", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_IDIV] = {"IDIV", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_MOD] = {"MOD", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_CONVERT] = {"CONVERT", {"destination", "value"}, 2, 3},
        [FPAS_OP_COMPARE] = {"COMPARE", {"destination", "left", "right", "predicate"}, 4, 7},
        [FPAS_OP_BOOL_NOT] = {"BOOL_NOT", {"destination", "value"}, 2, 3},
        [FPAS_OP_MAKE_AGGREGATE] = {"MAKE_AGGREGATE", {"destination", "elementBase", "count"}, 3, 1},
        [FPAS_OP_MAKE_VARIANT] = {"MAKE_VARIANT", {"destination", "tag", "fieldBase", "count"}, 4, 1},
        [FPAS_OP_GET_FIELD] = {"GET_FIELD", {"destination", "aggregate", "field"}, 3, 3},
        [FPAS_OP_REPLACE_FIELD] = {"REPLACE_FIELD", {"destination", "aggregate", "field", "value"}, 4, 11},
        [FPAS_OP_GET_INDEX] = {"GET_INDEX", {"destination", "container", "index"}, 3, 7},
        [FPAS_OP_REPLACE_INDEX] = {"REPLACE_INDEX", {"destination", "container", "index", "value"}, 4, 15},
        [FPAS_OP_GET_TAG] = {"GET_TAG", {"destination", "variant"}, 2, 3},
        [FPAS_OP_DICT_KEY_AT] = {"DICT_KEY_AT", {"destination", "dictionary", "position"}, 3, 7},
        [FPAS_OP_MAKE_CLOSURE] = {"MAKE_CLOSURE", {"destination", "function", "captureBase", "count"}, 4, 5},
        [FPAS_OP_GLOBAL_GET] = {"GLOBAL_GET", {"destination", "global"}, 2, 1},
        [FPAS_OP_GLOBAL_SET] = {"GLOBAL_SET", {"global", "value"}, 2, 2},
        [FPAS_OP_ENUM_ORDINAL] = {"ENUM_ORDINAL", {"destination", "enum"}, 2, 3},
        [FPAS_OP_LENGTH] = {"LENGTH", {"destination", "container"}, 2, 3},
        [FPAS_OP_CONTAINS] = {"CONTAINS", {"destination", "container", "candidate"}, 3, 7},
        [FPAS_OP_STRING_CHR] = {"STRING_CHR", {"destination", "scalar"}, 2, 3},
        [FPAS_OP_CONCAT] = {"CONCAT", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_APPEND_ITEM] = {"APPEND_ITEM", {"destination", "array", "item"}, 3, 7},
        [FPAS_OP_LOCAL_PLACE] = {"LOCAL_PLACE", {"destination", "local"}, 2, 3},
        [FPAS_OP_GLOBAL_PLACE] = {"GLOBAL_PLACE", {"destination", "global"}, 2, 1},
        [FPAS_OP_FIELD_PLACE] = {"FIELD_PLACE", {"destination", "base", "field"}, 3, 3},
        [FPAS_OP_INDEX_PLACE] = {"INDEX_PLACE", {"destination", "base", "index"}, 3, 7},
        [FPAS_OP_BORROW] = {"BORROW", {"destination", "place", "mode"}, 3, 3},
        [FPAS_OP_LOAD_BORROW] = {"LOAD_BORROW", {"destination", "borrow"}, 2, 3},
        [FPAS_OP_STORE_BORROW] = {"STORE_BORROW", {"borrow", "value"}, 2, 3},
        [FPAS_OP_END_BORROW] = {"END_BORROW", {"borrow"}, 1, 1},
        [FPAS_OP_MOVE_OWNED] = {"MOVE_OWNED", {"destination", "source"}, 2, 3},
        [FPAS_OP_CLEANUP_PUSH] = {"CLEANUP_PUSH", {"owner"}, 1, 1},
        [FPAS_OP_CLEANUP_POP] = {"CLEANUP_POP", {"count"}, 1, 0},
        [FPAS_OP_DROP_OWNER] = {"DROP_OWNER", {"owner"}, 1, 1},
        [FPAS_OP_RAISE] = {"RAISE", {"message", "code"}, 2, 1},
        [FPAS_OP_TAKE_FIELD] = {"TAKE_FIELD", {"destination", "owner", "field"}, 3, 3},
        [FPAS_OP_STRING_UTF8_BYTES] = {"STRING_UTF8_BYTES", {"destination", "string"}, 2, 3},
        [FPAS_OP_STRING_HASH] = {"STRING_HASH", {"destination", "string"}, 2, 3},
        [FPAS_OP_STRING_FROM_UTF8] = {"STRING_FROM_UTF8", {"destination", "bytes", "start", "count"}, 4, 15},
        [FPAS_OP_ARGUMENTS] = {"ARGUMENTS", {"destination"}, 1, 1},
        [FPAS_OP_RUN_GRAPH] = {"RUN_GRAPH", {"graph", "captureBase", "resultBase", "cpuPercent"}, 4, 0},
        [FPAS_OP_APPEND_OWNED] = {"APPEND_OWNED", {"destination", "array", "element"}, 3, 7},
        [FPAS_OP_CALL_C] = {"CALL_C", {"destination", "cImport", "argumentBase", "count"}, 4, 5},
        [FPAS_OP_PLATFORM] = {"PLATFORM", {"destination"}, 1, 1},
        [FPAS_OP_EXECUTABLE_PATH] = {"EXECUTABLE_PATH", {"destination"}, 1, 1},
        [FPAS_OP_SET_EXIT_CODE] = {"SET_EXIT_CODE", {"value"}, 1, 1},
        [FPAS_OP_OBJECT_BUNDLE] = {"OBJECT_BUNDLE", {"destination"}, 1, 1},
        [FPAS_OP_DICT_TRY_GET] = {"DICT_TRY_GET", {"destination", "dictionary", "key"}, 3, 7},
        [FPAS_OP_DICT_REMOVE] = {"DICT_REMOVE", {"destination", "dictionary", "key"}, 3, 7},
        [FPAS_OP_ARRAY_SLICE] = {"ARRAY_SLICE", {"destination", "array", "start", "count"}, 4, 15},
        [FPAS_OP_ALLOC] = {"ALLOC", {"destination", "bytes"}, 2, 3},
        [FPAS_OP_FREE] = {"FREE", {"address"}, 1, 1},
        [FPAS_OP_LOAD_U64] = {"LOAD_U64", {"destination", "base", "offset"}, 3, 7},
        [FPAS_OP_STORE_U64] = {"STORE_U64", {"base", "offset", "value"}, 3, 7},
        [FPAS_OP_RAW_ABORT] = {"RAW_ABORT", {NULL}, 0, 0},
        [FPAS_OP_LOAD_U8] = {"LOAD_U8", {"destination", "base", "offset"}, 3, 7},
        [FPAS_OP_STORE_U8] = {"STORE_U8", {"base", "offset", "value"}, 3, 7},
        [FPAS_OP_LOAD_ADDRESS] = {"LOAD_ADDRESS", {"destination", "base", "offset"}, 3, 7},
        [FPAS_OP_STORE_ADDRESS] = {"STORE_ADDRESS", {"base", "offset", "value"}, 3, 7},
        [FPAS_OP_ZERO_MEMORY] = {"ZERO_MEMORY", {"base", "bytes"}, 2, 3},
        [FPAS_OP_COPY_MEMORY] = {"COPY_MEMORY", {"destination", "source", "bytes"}, 3, 7},
        [FPAS_OP_RUNTIME_SERVICE] = {"RUNTIME_SERVICE", {"destination", "arguments", "service"}, 3, 1},
        [FPAS_OP_STATIC_TEXT] = {"STATIC_TEXT", {"destination", "text"}, 2, 1},
        [FPAS_OP_RUNTIME_CALLBACK] = {"RUNTIME_CALLBACK", {"destination", "routine"}, 2, 1},
        [FPAS_OP_SSE32] = {"SSE32", {"destination", "left", "right", "operation"}, 4, 7},
        [FPAS_OP_INVOKE_NATIVE] = {"INVOKE_NATIVE", {"destination", "code", "arguments", "closure"}, 4, 15},
        [FPAS_OP_RUNTIME_STACK] = {"RUNTIME_STACK", {"destination", "bytes"}, 2, 1},
        [FPAS_OP_RUNTIME_IMAGE] = {"RUNTIME_IMAGE", {"destination", "kind", "bytes"}, 3, 1},
        [FPAS_OP_ATOMIC] = {"ATOMIC", {"destination", "argumentBase", "count", "operation"}, 4, 0},
        [FPAS_OP_BYTES_SLICE] = {"BYTES_SLICE", {"destination", "bytes", "offset", "count"}, 4, 15},
        [FPAS_OP_GENERATE_PARALLEL] = {"GENERATE_PARALLEL", {"destination", "item", "count"}, 3, 7},
        [FPAS_OP_BIT_AND] = {"BIT_AND", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_BIT_OR] = {"BIT_OR", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_BIT_XOR] = {"BIT_XOR", {"destination", "left", "right"}, 3, 7},
        [FPAS_OP_BIT_NOT] = {"BIT_NOT", {"destination", "value"}, 2, 3},
        [FPAS_OP_SHL] = {"SHL", {"destination", "value", "count"}, 3, 7},
        [FPAS_OP_SHR] = {"SHR", {"destination", "value", "count"}, 3, 7}
    };
    if (opcode >= sizeof(operations) / sizeof(operations[0]) || operations[opcode].name == NULL) {
        return NULL;
    }
    return &operations[opcode];
}

FpasRegisterAccess fpas_register_access(FpasInstruction instruction)
{
    FpasRegisterAccess access = {.write = FPAS_NONE, .clear = FPAS_NONE};
    switch (instruction.opcode) {
    case FPAS_OP_RETURN:
    case FPAS_OP_BRANCH:
    case FPAS_OP_RAISE:
    case FPAS_OP_CLEANUP_PUSH:
    case FPAS_OP_SET_EXIT_CODE:
    case FPAS_OP_FREE:
        access.read_mask = 1;
        break;
    case FPAS_OP_STORE_U64:
    case FPAS_OP_STORE_U8:
    case FPAS_OP_STORE_ADDRESS:
    case FPAS_OP_COPY_MEMORY:
        access.read_mask = 7;
        break;
    case FPAS_OP_ZERO_MEMORY:
        access.read_mask = 3;
        break;
    case FPAS_OP_RETURN_VOID:
    case FPAS_OP_JUMP:
    case FPAS_OP_CLEANUP_POP:
    case FPAS_OP_RUN_GRAPH:
    case FPAS_OP_RAW_ABORT:
        break;
    case FPAS_OP_CLEAR:
    case FPAS_OP_END_BORROW:
    case FPAS_OP_DROP_OWNER:
        access.read_mask = instruction.opcode == FPAS_OP_CLEAR ? 0 : 1;
        access.clear = instruction.a;
        break;
    case FPAS_OP_MOVE_OWNED:
        access.read_mask = 2;
        access.clear = instruction.b;
        access.write = instruction.a;
        break;
    case FPAS_OP_GLOBAL_SET:
        access.read_mask = 2;
        break;
    case FPAS_OP_STORE_BORROW:
        access.read_mask = 3;
        break;
    case FPAS_OP_MAKE_AGGREGATE:
    case FPAS_OP_ATOMIC:
        access.first = instruction.b;
        access.count = instruction.c;
        access.write = instruction.a;
        break;
    case FPAS_OP_RUNTIME_SERVICE:
        access.first = instruction.b;
        access.count = 4;
        access.write = instruction.a;
        break;
    case FPAS_OP_CALL:
    case FPAS_OP_CALL_VALUE:
    case FPAS_OP_HOST_CALL:
    case FPAS_OP_CALL_C:
    case FPAS_OP_MAKE_VARIANT:
    case FPAS_OP_MAKE_CLOSURE:
        access.read_mask = instruction.opcode == FPAS_OP_CALL_VALUE ? 2 : 0;
        access.first = instruction.c;
        access.count = instruction.d;
        access.write = instruction.a;
        break;
    default:
        access.read_mask = fpas_operation_info(instruction.opcode)->register_mask & 14u;
        access.write = instruction.a;
        break;
    }
    return access;
}

const FpasTypeDescriptor *fpas_type_descriptor(const FpasTypeDescriptor *types, size_t count, FpasTypeId id)
{
    if (id < FPAS_FIRST_DESCRIPTOR || id - FPAS_FIRST_DESCRIPTOR >= count) {
        return NULL;
    }
    return &types[id - FPAS_FIRST_DESCRIPTOR];
}

bool fpas_host_resource(const FpasTypeDescriptor *type)
{
    return type != NULL && type->kind == FPAS_TYPE_KIND_HOST_RESOURCE;
}

bool fpas_owned_record(const FpasTypeDescriptor *type)
{
    return type != NULL && type->kind == FPAS_TYPE_KIND_RECORD && type->as.record.release_index != 0;
}

bool fpas_release_target(const FpasProgram *program, uint32_t function)
{
    const FpasSignature *signature = &program->types[program->functions[function].signature].as.callable;
    if (signature->parameter_count != 1 || fpas_parameter_mode(signature, 0) != FPAS_MODE_RESOURCE) {
        return false;
    }
    const FpasTypeDescriptor *type =
        fpas_type_descriptor(program->types, program->type_count, signature->parameter_types[0]);
    return fpas_owned_record(type) && type->as.record.release_index - 1 == function;
}

bool fpas_callable_type(const FpasTypeDescriptor *type)
{
    return type != NULL && type->kind == FPAS_TYPE_KIND_CALLABLE;
}

bool fpas_c_pointer_type(const FpasTypeDescriptor *type)
{
    return type != NULL && type->kind == FPAS_TYPE_KIND_C_POINTER;
}

bool fpas_c_option_pointer_type(const FpasTypeDescriptor *types, size_t count, FpasTypeId id)
{
    const FpasTypeDescriptor *type = fpas_type_descriptor(types, count, id);
    return type != NULL && type->kind == FPAS_TYPE_KIND_OPTION &&
           fpas_c_pointer_type(fpas_type_descriptor(types, count, type->as.element));
}

bool fpas_compound_type(const FpasTypeDescriptor *type)
{
    return type != NULL && type->kind >= FPAS_TYPE_KIND_ARRAY && type->kind <= FPAS_TYPE_KIND_RESULT;
}

FpasTypeId fpas_storage_type(FpasTypeId id, const FpasTypeDescriptor *type)
{
    if (type != NULL) {
        switch (type->kind) {
        case FPAS_TYPE_KIND_DISTINCT: return type->as.distinct.base;
        case FPAS_TYPE_KIND_SUBRANGE: return FPAS_TYPE_INT64;
        default: break;
        }
    }
    return id;
}

int64_t fpas_signed_int64(uint64_t bits)
{
    return bits <= INT64_MAX ? (int64_t)bits : -1 - (int64_t)(UINT64_MAX - bits);
}

bool fpas_value_within_bounds(const FpasTypeDescriptor *type, FpasBits bits)
{
    if (type == NULL || type->kind != FPAS_TYPE_KIND_SUBRANGE) {
        return true;
    }
    int64_t value = fpas_signed_int64(bits.low);
    return value >= type->as.subrange.low && value <= type->as.subrange.high;
}

bool fpas_reference_type(const FpasTypeDescriptor *types, size_t count, FpasTypeId id)
{
    const FpasTypeDescriptor *type = fpas_type_descriptor(types, count, id);
    return fpas_storage_type(id, type) == FPAS_TYPE_STRING ||
           fpas_compound_type(type) || fpas_callable_type(type) || fpas_host_resource(type);
}

bool fpas_fieldless_enum(const FpasTypeDescriptor *type)
{
    return type != NULL && type->kind == FPAS_TYPE_KIND_ENUM && type->as.sum.flavor == 0;
}

uint32_t fpas_variant_count(const FpasTypeDescriptor *type)
{
    if (type != NULL) {
        switch (type->kind) {
        case FPAS_TYPE_KIND_ENUM: return type->as.sum.count;
        case FPAS_TYPE_KIND_OPTION:
        case FPAS_TYPE_KIND_RESULT: return 2;
        default: break;
        }
    }
    return 0;
}

uint32_t fpas_field_count(const FpasTypeDescriptor *type, uint32_t tag)
{
    switch (type->kind) {
    case FPAS_TYPE_KIND_RECORD: return type->as.record.field_count;
    case FPAS_TYPE_KIND_ENUM: return type->as.sum.variants[tag].field_count;
    case FPAS_TYPE_KIND_OPTION: return tag;
    case FPAS_TYPE_KIND_RESULT: return 1;
    default: return 0;
    }
}

FpasTypeId fpas_slot_type(const FpasTypeDescriptor *type, uint32_t tag, size_t index)
{
    switch (type->kind) {
    case FPAS_TYPE_KIND_ARRAY:
    case FPAS_TYPE_KIND_OPTION: return type->as.element;
    case FPAS_TYPE_KIND_DICTIONARY: return index % 2 == 0 ? type->as.pair.first : type->as.pair.second;
    case FPAS_TYPE_KIND_RECORD: return type->as.record.fields[index].type;
    case FPAS_TYPE_KIND_ENUM: return type->as.sum.variants[tag].fields[index].type;
    case FPAS_TYPE_KIND_RESULT: return tag == 0 ? type->as.pair.first : type->as.pair.second;
    default: return FPAS_TYPE_VOID;
    }
}

const char *fpas_os_name(uint32_t os)
{
    switch (os) {
    case FPAS_OS_WINDOWS: return "windows";
    case FPAS_OS_LINUX: return "linux";
    case FPAS_OS_MACOS: return "macos";
    default: return "unknown";
    }
}
