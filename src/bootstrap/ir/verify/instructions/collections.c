/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/instructions/collections.h"
#include "verify/layout/types.h"

static const char *verify_constructor(const FpasProgram *program, const FpasFunction *function,
                                      FpasInstruction instruction, const uint8_t *layouts)
{
    const FpasTypeId *types = function->register_types;
    const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count,
                                                              types[instruction.a]);
    bool variant = instruction.opcode == FPAS_OP_MAKE_VARIANT;
    uint32_t tag = variant ? instruction.b : 0;
    uint32_t first = variant ? instruction.c : instruction.b;
    uint32_t count = variant ? instruction.d : instruction.c;
    if ((count == 0 && first != 0) || first > function->register_count ||
        count > function->register_count - first || type == NULL) {
        return "Invalid constructor type or register window";
    }
    if (variant) {
        if (tag >= fpas_variant_count(type) || count != fpas_field_count(type, tag)) {
            return "Invalid variant tag or payload count";
        }
    } else if (type->kind != FPAS_TYPE_KIND_ARRAY &&
               !(type->kind == FPAS_TYPE_KIND_DICTIONARY && count % 2 == 0) &&
               !(type->kind == FPAS_TYPE_KIND_RECORD && count == type->as.record.field_count)) {
        return "Invalid aggregate type or element count";
    }
    for (uint32_t index = 0; index < count; ++index) {
        FpasTypeId expected = fpas_slot_type(type, tag, index);
        FpasRegisterRole role = fpas_layout_owns(layouts, expected) ? FPAS_ROLE_OWNER : FPAS_ROLE_VALUE;
        if (fpas_register_role(function, first + index) != role || types[first + index] != expected) {
            return "Constructor register type does not match the value layout";
        }
    }
    return NULL;
}

bool fpas_verify_field(const FpasTypeDescriptor *type, uint32_t field, FpasTypeId expected)
{
    if (type == NULL) {
        return false;
    }
    uint32_t tags = type->kind == FPAS_TYPE_KIND_RECORD ? 1 : fpas_variant_count(type);
    for (uint32_t tag = 0; tag < tags; ++tag) {
        if (field < fpas_field_count(type, tag) && fpas_slot_type(type, tag, field) == expected) {
            return true;
        }
    }
    return false;
}

const char *fpas_verify_collection(const FpasProgram *program, const FpasFunction *function,
                                      FpasInstruction instruction, const uint8_t *layouts)
{
    if (instruction.opcode == FPAS_OP_MAKE_AGGREGATE || instruction.opcode == FPAS_OP_MAKE_VARIANT) {
        return verify_constructor(program, function, instruction, layouts);
    }

    const FpasTypeId *types = function->register_types;
    FpasTypeId destination = types[instruction.a];
    FpasTypeId container = types[instruction.b];
    const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count, container);
    bool string = container == FPAS_TYPE_STRING;
    bool array = type != NULL && type->kind == FPAS_TYPE_KIND_ARRAY;
    bool dictionary = type != NULL && type->kind == FPAS_TYPE_KIND_DICTIONARY;
    FpasTypeId index_type = dictionary ? type->as.pair.first : FPAS_TYPE_INT64;
    FpasTypeId element = dictionary ? type->as.pair.second : array ? type->as.element : FPAS_TYPE_STRING;
    uint32_t index = instruction.c;
    switch (instruction.opcode) {
    case FPAS_OP_GET_FIELD:
        return fpas_verify_field(type, index, destination) ? NULL : "GET_FIELD has no matching field type";
    case FPAS_OP_REPLACE_FIELD:
        return destination == container && fpas_verify_field(type, index, types[instruction.d]) ?
               NULL : "REPLACE_FIELD has no matching aggregate and field type";
    case FPAS_OP_GET_TAG:
        return destination == FPAS_TYPE_INT64 && fpas_variant_count(type) != 0 ?
               NULL : "GET_TAG requires a sum value and an int64 destination";
    case FPAS_OP_ENUM_ORDINAL:
        return destination == FPAS_TYPE_INT64 && fpas_fieldless_enum(type) ?
               NULL : "ENUM_ORDINAL requires a fieldless enum and an int64 destination";
    case FPAS_OP_LENGTH:
        return destination == FPAS_TYPE_INT64 && (string || array || dictionary) ?
               NULL : "LENGTH requires a string, array or dictionary and an int64 destination";
    case FPAS_OP_GET_INDEX:
        return (string || array || dictionary) && types[index] == index_type &&
               destination == (string ? FPAS_TYPE_CHAR : element) ?
               NULL : "GET_INDEX requires matching index and element types";
    case FPAS_OP_REPLACE_INDEX:
        return (array || dictionary) && destination == container && types[index] == index_type &&
               types[instruction.d] == element ? NULL : "REPLACE_INDEX requires matching container, index and element types";
    case FPAS_OP_DICT_TRY_GET: {
        const FpasTypeDescriptor *output = fpas_type_descriptor(program->types, program->type_count,
                                                                destination);
        return dictionary && !fpas_layout_owns(layouts, container) && types[index] == index_type &&
               output != NULL && output->kind == FPAS_TYPE_KIND_OPTION && output->as.element == element ?
               NULL : "DICT_TRY_GET requires a non-owning dictionary, its key, and an option of its value type";
    }
    case FPAS_OP_DICT_REMOVE:
        return dictionary && !fpas_layout_owns(layouts, container) && types[index] == index_type &&
               destination == container ? NULL : "DICT_REMOVE requires a non-owning dictionary and its key";
    case FPAS_OP_ARRAY_SLICE:
        return array && !fpas_layout_owns(layouts, container) && destination == container &&
               types[index] == FPAS_TYPE_INT64 && types[instruction.d] == FPAS_TYPE_INT64 ?
               NULL : "ARRAY_SLICE requires a non-owning array and int64 bounds";
    case FPAS_OP_DICT_KEY_AT:
        return dictionary && types[index] == FPAS_TYPE_INT64 && destination == index_type ?
               NULL : "DICT_KEY_AT requires an int64 position and a matching key destination";
    case FPAS_OP_CONTAINS:
        return destination == FPAS_TYPE_BOOLEAN && (string || array || dictionary) &&
               types[index] == (dictionary ? index_type : element) &&
               !fpas_layout_flags(layouts, types[index]) ?
               NULL : "CONTAINS requires a matching comparable candidate type";
    case FPAS_OP_STRING_CHR:
        return destination == FPAS_TYPE_STRING && (container == FPAS_TYPE_INT64 || container == FPAS_TYPE_CHAR) ?
               NULL : "STRING_CHR requires an int64 code point or char and a string destination";
    case FPAS_OP_APPEND_ITEM:
        return array && instruction.a == instruction.b && !fpas_layout_owns(layouts, container) &&
               types[index] == element ? NULL : "APPEND_ITEM requires a non-owning accumulator and matching element";
    case FPAS_OP_CONCAT:
        return (string || array) && destination == container && types[index] == container &&
               !fpas_layout_owns(layouts, container) ?
               NULL : "CONCAT requires two strings or two arrays of the destination type";
    case FPAS_OP_STRING_UTF8_BYTES: {
        const FpasTypeDescriptor *output = fpas_type_descriptor(program->types, program->type_count,
                                                                    destination);
        return string && output != NULL && output->kind == FPAS_TYPE_KIND_ARRAY &&
               output->as.element == FPAS_TYPE_UINT8 ?
               NULL : "STRING_UTF8_BYTES requires a string and an array of uint8 destination";
    }
    case FPAS_OP_STRING_HASH:
        return string && destination == FPAS_TYPE_UINT64 ?
               NULL : "STRING_HASH requires a string and a uint64 destination";
    case FPAS_OP_STRING_FROM_UTF8: {
        const FpasTypeDescriptor *output = fpas_type_descriptor(program->types, program->type_count,
                                                                    destination);
        bool valid_dest = destination == FPAS_TYPE_STRING ||
                          (output != NULL && output->kind == FPAS_TYPE_KIND_OPTION &&
                           output->as.element == FPAS_TYPE_STRING);
        return array && element == FPAS_TYPE_UINT8 && valid_dest &&
               types[index] == FPAS_TYPE_INT64 && types[instruction.d] == FPAS_TYPE_INT64 ?
               NULL : "STRING_FROM_UTF8 requires a byte array, int64 bounds, and a string or option of string destination";
    }
    case FPAS_OP_BYTES_SLICE:
        return array && element == FPAS_TYPE_UINT8 && destination == container &&
               types[index] == FPAS_TYPE_INT64 && types[instruction.d] == FPAS_TYPE_INT64 ?
               NULL : "BYTES_SLICE requires matching byte arrays and an int64 offset and count";
    default:
        return "Unknown collection instruction";
    }
}
