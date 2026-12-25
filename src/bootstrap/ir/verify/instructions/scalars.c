/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/instructions/scalars.h"
#include "verify/layout/types.h"
#include "numeric/integer.h"
#include "numeric/number.h"

static bool is_distinct(const FpasTypeDescriptor *type)
{
    return type != NULL && type->kind == FPAS_TYPE_KIND_DISTINCT;
}

const char *fpas_verify_scalar(const FpasProgram *program, const FpasTypeId *types,
                                 FpasInstruction instruction, const uint8_t *layouts)
{
    FpasTypeId destination = types[instruction.a];
    FpasTypeId source = types[instruction.b];
    const FpasTypeDescriptor *source_type = fpas_type_descriptor(program->types, program->type_count, source);
    FpasTypeId source_storage = fpas_storage_type(source, source_type);

    if (instruction.opcode == FPAS_OP_COMPARE) {
        bool ordered = fpas_is_number(source_storage) || source_storage == FPAS_TYPE_STRING ||
                       source_storage == FPAS_TYPE_CHAR ||
                       fpas_fieldless_enum(source_type);
        return destination == FPAS_TYPE_BOOLEAN && source == types[instruction.c] &&
               instruction.d <= 5 && (ordered || instruction.d <= 1) &&
               !fpas_layout_flags(layouts, source) ?
               NULL : "Invalid comparison predicate or register type";
    }
    if (instruction.opcode == FPAS_OP_CONVERT) {
        if ((source == FPAS_TYPE_ADDRESS && destination == FPAS_TYPE_UINT64) ||
            (source == FPAS_TYPE_UINT64 && destination == FPAS_TYPE_ADDRESS) ||
            (source == FPAS_TYPE_CHAR && destination == FPAS_TYPE_INT64) ||
            (source == FPAS_TYPE_INT64 && destination == FPAS_TYPE_CHAR)) {
            return NULL;
        }
        const FpasTypeDescriptor *target = fpas_type_descriptor(program->types, program->type_count, destination);
        FpasTypeId destination_storage = fpas_storage_type(destination, target);
        if (is_distinct(source_type) || is_distinct(target)) {
            return source == destination_storage || destination == source_storage ?
                   NULL : "Distinct conversion requires the declared underlying type";
        }
        return fpas_is_number(source_storage) && fpas_is_number(destination_storage) ?
               NULL : "CONVERT requires numeric registers or a distinct wrap or unwrap";
    }
    if (destination != source || !fpas_is_number(source_storage) ||
        (instruction.opcode != FPAS_OP_NEG && instruction.opcode != FPAS_OP_BIT_NOT &&
         destination != types[instruction.c])) {
        return "Arithmetic requires matching numeric register types";
    }

    const FpasIntegerType *integer = fpas_integer_type((uint8_t)source_storage);
    switch (instruction.opcode) {
    case FPAS_OP_NEG:
        return integer == NULL || integer->is_signed ? NULL : "NEG requires a signed numeric type";
    case FPAS_OP_DIV:
        return integer == NULL ? NULL : "DIV requires a floating-point or decimal type";
    case FPAS_OP_IDIV:
    case FPAS_OP_MOD:
        return integer != NULL ? NULL : "IDIV and MOD require an integer type";
    case FPAS_OP_BIT_AND:
    case FPAS_OP_BIT_OR:
    case FPAS_OP_BIT_XOR:
    case FPAS_OP_BIT_NOT:
    case FPAS_OP_SHL:
    case FPAS_OP_SHR:
        return integer != NULL ? NULL : "Bitwise operators require an integer type";
    default:
        return NULL;
    }
}
