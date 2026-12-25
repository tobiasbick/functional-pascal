/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "numeric/integer.h"
#include "numeric/real.h"

bool fpas_is_number(FpasTypeId type)
{
    return type >= FPAS_TYPE_INT8 && type <= FPAS_TYPE_DECIMAL;
}

bool fpas_number_bits_valid(uint8_t type, FpasBits bits)
{
    const FpasIntegerType *integer = fpas_integer_type(type);
    if (integer != NULL) {
        return fpas_integer_bits_valid(integer, bits);
    }
    const FpasBinaryFormat *binary = fpas_binary_format(type);
    if (binary != NULL) {
        return fpas_binary_finite(binary, bits);
    }
    return type == FPAS_TYPE_DECIMAL && fpas_decimal_bits_valid(bits);
}

size_t fpas_number_wire_size(uint8_t type)
{
    const FpasIntegerType *integer = fpas_integer_type(type);
    if (integer != NULL) {
        return integer->width / 8;
    }
    const FpasBinaryFormat *binary = fpas_binary_format(type);
    if (binary != NULL) {
        return binary->width / 8;
    }
    return type == FPAS_TYPE_DECIMAL ? FPAS_DECIMAL_WIRE_SIZE : 0;
}

FpasNumberStatus fpas_number_operation(uint16_t opcode, uint8_t type,
    FpasBits left, FpasBits right, FpasBits *result)
{
    const FpasIntegerType *integer = fpas_integer_type(type);
    if (integer != NULL) {
        FpasIntegerStatus status = fpas_integer_operation(opcode, integer, left, right, result);
        if (status == FPAS_INTEGER_DIVIDE_BY_ZERO) {
            return FPAS_NUMBER_DIVIDE_BY_ZERO;
        }
        return status == FPAS_INTEGER_OK ? FPAS_NUMBER_OK : FPAS_NUMBER_OUT_OF_RANGE;
    }
    if (type == FPAS_TYPE_DECIMAL) {
        return fpas_decimal_operation(opcode, left, right, result);
    }
    return fpas_binary_operation(opcode, type, left, right, result);
}

const char *fpas_number_text(uint8_t type, FpasBits value, char text[FPAS_NUMBER_TEXT_SIZE])
{
    const FpasIntegerType *integer = fpas_integer_type(type);
    if (integer != NULL) {
        return fpas_integer_decimal(integer, value, text);
    }
    if (type == FPAS_TYPE_DECIMAL) {
        fpas_decimal_text(value, text);
    } else {
        const FpasBinaryFormat *binary = fpas_binary_format(type);
        if (binary == NULL) {
            text[0] = '\0';
            return text;
        }
        fpas_binary_text(binary, value, text);
    }
    return text;
}
