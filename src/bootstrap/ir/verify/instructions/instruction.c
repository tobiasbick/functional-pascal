/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/instructions/instruction.h"
#include "verify/instructions/collections.h"
#include "verify/instructions/links.h"
#include "verify/instructions/scalars.h"
#include "verify/graph/graphs.h"
#include "verify/layout/types.h"
#include "verify/ownership.h"
#include "verify/places.h"

const char *fpas_verify_instruction(const FpasProgram *program, const FpasFunction *function,
                                      size_t pc, FpasInstruction instruction,
                                      const uint8_t *layouts)
{
    const FpasOperationInfo *info = fpas_operation_info(instruction.opcode);
    if (info == NULL) {
        return "Unknown instruction opcode";
    }
    if (instruction.flags != 0) {
        return "Expected zero in instruction flags";
    }
    const uint32_t operands[] = {instruction.a, instruction.b, instruction.c, instruction.d};
    for (uint8_t index = info->count; index < 4; ++index) {
        if (operands[index] != 0) {
            return "Expected zero in unused instruction operands";
        }
    }
    if (instruction.opcode != FPAS_OP_JUMP && instruction.opcode != FPAS_OP_BRANCH &&
        instruction.opcode != FPAS_OP_RETURN && instruction.opcode != FPAS_OP_RETURN_VOID &&
        instruction.opcode != FPAS_OP_RAISE &&
        instruction.opcode != FPAS_OP_RAW_ABORT &&
        pc + 1 == function->instruction_count) {
        return "Instruction falls off the end of its function";
    }
    if (instruction.opcode == FPAS_OP_CALL || instruction.opcode == FPAS_OP_CALL_VALUE ||
        instruction.opcode == FPAS_OP_HOST_CALL || instruction.opcode == FPAS_OP_CALL_C) {
        return fpas_verify_link(program, function, instruction, layouts);
    }

    for (uint8_t index = 0; index < info->count; ++index) {
        if ((info->register_mask & (1u << index)) != 0 && operands[index] >= function->register_count) {
            return "Register operand is out of range";
        }
    }
    if ((instruction.opcode >= FPAS_OP_MOVE_OWNED && instruction.opcode <= FPAS_OP_TAKE_FIELD) ||
        instruction.opcode == FPAS_OP_APPEND_OWNED ||
        (instruction.opcode == FPAS_OP_BORROW && instruction.c == FPAS_MODE_RESOURCE)) {
        return fpas_verify_owner_instruction(program, function, instruction, layouts);
    }
    if (instruction.opcode >= FPAS_OP_LOCAL_PLACE && instruction.opcode <= FPAS_OP_END_BORROW) {
        return fpas_verify_place(program, function, instruction, layouts);
    }
    for (uint8_t index = 0; index < info->count; ++index) {
        if ((info->register_mask & (1u << index)) != 0) {
            FpasRegisterRole role = fpas_register_role(function, operands[index]);
            bool owner_operand = role == FPAS_ROLE_OWNER &&
                                 (instruction.opcode == FPAS_OP_RETURN ||
                                  ((instruction.opcode == FPAS_OP_MAKE_AGGREGATE ||
                                    instruction.opcode == FPAS_OP_MAKE_VARIANT) && index == 0));
            if (index == 0 && role == FPAS_ROLE_BORROW &&
                (instruction.opcode == FPAS_OP_GET_FIELD || instruction.opcode == FPAS_OP_GET_INDEX)) {
                FpasRegisterRole parent = fpas_register_role(function, instruction.b);
                owner_operand = (parent == FPAS_ROLE_OWNER || parent == FPAS_ROLE_BORROW) &&
                                fpas_layout_owns(layouts, function->register_types[instruction.a]);
                if (instruction.opcode == FPAS_OP_GET_INDEX) {
                    const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count,
                                                                          function->register_types[instruction.b]);
                    owner_operand = owner_operand && type != NULL && type->kind == FPAS_TYPE_KIND_ARRAY;
                }
            }
            if (index == 1 && (role == FPAS_ROLE_OWNER || role == FPAS_ROLE_BORROW)) {
                switch (instruction.opcode) {
                case FPAS_OP_GET_FIELD:
                case FPAS_OP_GET_TAG:
                case FPAS_OP_LENGTH:
                case FPAS_OP_DICT_KEY_AT:
                case FPAS_OP_GET_INDEX:
                case FPAS_OP_CONTAINS:
                    owner_operand = fpas_layout_owns(layouts, function->register_types[operands[index]]);
                    break;
                default: break;
                }
            }
            if (role != FPAS_ROLE_VALUE && !owner_operand &&
                !(instruction.opcode == FPAS_OP_CLEAR && role == FPAS_ROLE_PLACE) &&
                !(instruction.opcode == FPAS_OP_MAKE_CLOSURE && index == 2)) {
                return "Instruction operand has an incompatible register role";
            }
        }
    }
    const FpasTypeId *types = function->register_types;
    uint32_t a = instruction.a;
    uint32_t b = instruction.b;
    uint32_t c = instruction.c;
    FpasTypeId result = program->types[function->signature].as.callable.result_type;

    switch (instruction.opcode) {
    case FPAS_OP_LOAD_CONST:
        return b < program->constant_count && types[a] == program->constants[b].type ?
               NULL : "LOAD_CONST index or type does not match the destination";
    case FPAS_OP_COPY:
        return types[a] == types[b] ? NULL : "COPY requires registers of the same type";
    case FPAS_OP_BOOL_NOT:
        return types[a] == FPAS_TYPE_BOOLEAN && types[b] == FPAS_TYPE_BOOLEAN ?
               NULL : "Boolean operations require boolean registers";
    case FPAS_OP_NEG:
    case FPAS_OP_ADD:
    case FPAS_OP_SUB:
    case FPAS_OP_MUL:
    case FPAS_OP_DIV:
    case FPAS_OP_IDIV:
    case FPAS_OP_MOD:
    case FPAS_OP_BIT_AND:
    case FPAS_OP_BIT_OR:
    case FPAS_OP_BIT_XOR:
    case FPAS_OP_BIT_NOT:
    case FPAS_OP_SHL:
    case FPAS_OP_SHR:
    case FPAS_OP_CONVERT:
    case FPAS_OP_COMPARE:
        return fpas_verify_scalar(program, types, instruction, layouts);
    case FPAS_OP_MAKE_CLOSURE:
    case FPAS_OP_GLOBAL_GET:
    case FPAS_OP_GLOBAL_SET:
        return fpas_verify_link(program, function, instruction, layouts);
    case FPAS_OP_CLEAR:
        return NULL;
    case FPAS_OP_ARGUMENTS: {
        const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count, types[a]);
        return type != NULL && type->kind == FPAS_TYPE_KIND_ARRAY && type->as.element == FPAS_TYPE_STRING ?
               NULL : "ARGUMENTS requires an array of string destination";
    }
    case FPAS_OP_PLATFORM:
        return types[a] == FPAS_TYPE_STRING ? NULL : "PLATFORM requires a string destination";
    case FPAS_OP_OBJECT_BUNDLE:
        return types[a] == FPAS_TYPE_ADDRESS ? NULL : "OBJECT_BUNDLE requires an address destination";
    case FPAS_OP_EXECUTABLE_PATH:
        return types[a] == FPAS_TYPE_STRING ? NULL : "EXECUTABLE_PATH requires a string destination";
    case FPAS_OP_SET_EXIT_CODE:
        return types[a] == FPAS_TYPE_UINT8 ? NULL : "SET_EXIT_CODE requires a uint8 value";
    case FPAS_OP_ALLOC:
    case FPAS_OP_FREE:
    case FPAS_OP_LOAD_U64:
    case FPAS_OP_STORE_U64:
    case FPAS_OP_LOAD_U8:
    case FPAS_OP_STORE_U8:
    case FPAS_OP_LOAD_ADDRESS:
    case FPAS_OP_STORE_ADDRESS:
    case FPAS_OP_ZERO_MEMORY:
    case FPAS_OP_COPY_MEMORY:
    case FPAS_OP_STATIC_TEXT:
    case FPAS_OP_RUNTIME_SERVICE:
    case FPAS_OP_ATOMIC:
    case FPAS_OP_SSE32:
    case FPAS_OP_INVOKE_NATIVE:
    case FPAS_OP_RUNTIME_STACK:
    case FPAS_OP_RAW_ABORT:
    case FPAS_OP_RUNTIME_CALLBACK:
    case FPAS_OP_RUNTIME_IMAGE:
        return fpas_verify_runtime_instruction(program, function, instruction);
    case FPAS_OP_MAKE_AGGREGATE:
    case FPAS_OP_MAKE_VARIANT:
    case FPAS_OP_GET_FIELD:
    case FPAS_OP_REPLACE_FIELD:
    case FPAS_OP_GET_TAG:
    case FPAS_OP_DICT_KEY_AT:
    case FPAS_OP_ENUM_ORDINAL:
    case FPAS_OP_GET_INDEX:
    case FPAS_OP_REPLACE_INDEX:
    case FPAS_OP_DICT_TRY_GET:
    case FPAS_OP_DICT_REMOVE:
    case FPAS_OP_ARRAY_SLICE:
    case FPAS_OP_LENGTH:
    case FPAS_OP_CONTAINS:
    case FPAS_OP_STRING_CHR:
    case FPAS_OP_CONCAT:
    case FPAS_OP_APPEND_ITEM:
    case FPAS_OP_STRING_UTF8_BYTES:
    case FPAS_OP_STRING_HASH:
    case FPAS_OP_STRING_FROM_UTF8:
    case FPAS_OP_BYTES_SLICE:
        return fpas_verify_collection(program, function, instruction, layouts);
    case FPAS_OP_JUMP:
        return a < function->instruction_count ? NULL : "JUMP target is out of range";
    case FPAS_OP_BRANCH:
        return types[a] == FPAS_TYPE_BOOLEAN && b < function->instruction_count && c < function->instruction_count ?
               NULL : "BRANCH requires a boolean and valid function-local targets";
    case FPAS_OP_RETURN:
        return types[a] == result ? NULL : "RETURN type does not match the function signature";
    case FPAS_OP_RETURN_VOID:
        return result == FPAS_TYPE_VOID ? NULL : "RETURN_VOID requires a procedure";
    case FPAS_OP_RUN_GRAPH:
        return fpas_verify_graph_instruction(program, function, instruction);
    case FPAS_OP_GENERATE_PARALLEL: {
        const FpasTypeDescriptor *array = fpas_type_descriptor(program->types, program->type_count, types[a]);
        const FpasTypeDescriptor *item = fpas_type_descriptor(program->types, program->type_count, types[b]);
        return array && array->kind == FPAS_TYPE_KIND_ARRAY && !fpas_layout_owns(layouts, types[a]) &&
               fpas_callable_type(item) && item->as.callable.parameter_count == 1 &&
               fpas_parameter_mode(&item->as.callable, 0) == FPAS_MODE_VALUE &&
               item->as.callable.parameter_types[0] == FPAS_TYPE_INT64 &&
               item->as.callable.result_type == array->as.element && types[c] == FPAS_TYPE_INT64 ?
               NULL : "GENERATE_PARALLEL requires a non-owning array, an index function, and an int64 count";
    }
    default:
        return "Unknown instruction opcode";
    }
}
