/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "program.h"
#include "numeric/integer.h"
#include "numeric/real.h"

const char *fpas_type_name(FpasTypeId type)
{
    switch (type) {
    case FPAS_TYPE_VOID: return "void";
    case FPAS_TYPE_BOOLEAN: return "boolean";
    case FPAS_TYPE_DECIMAL: return "decimal";
    case FPAS_TYPE_STRING: return "string";
    case FPAS_TYPE_CHAR: return "char";
    default: break;
    }

    if (type > FPAS_TYPE_DECIMAL) {
        return NULL;
    }
    const FpasIntegerType *integer = fpas_integer_type((uint8_t)type);
    if (integer != NULL) {
        return integer->name;
    }
    const FpasBinaryFormat *binary = fpas_binary_format((uint8_t)type);
    return binary == NULL ? NULL : binary->name;
}
