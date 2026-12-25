/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_NUMERIC_NUMBER_H
#define FPAS_NUMERIC_NUMBER_H

#include "program.h"

typedef enum {
    /* Computed a numeric result. */
    FPAS_NUMBER_OK,
    /* Unsupported operation, range violation, or invalid arithmetic result. */
    FPAS_NUMBER_OUT_OF_RANGE,
    /* Zero divisor for division or remainder. */
    FPAS_NUMBER_DIVIDE_BY_ZERO,
    /* Numeric backend could not allocate temporary storage. */
    FPAS_NUMBER_MEMORY
} FpasNumberStatus;

/* Capacity for formatted numeric text and size of a serialized decimal payload, in bytes. */
enum { FPAS_NUMBER_TEXT_SIZE = 48, FPAS_DECIMAL_WIRE_SIZE = 21 };

/* Test whether type identifies a primitive numeric format. */
bool fpas_is_number(FpasTypeId type);
/* Validate the finite canonical encoding of bits for primitive numeric type. */
bool fpas_number_bits_valid(uint8_t type, FpasBits bits);
/* Return the compiler IR byte width of primitive numeric type, or zero for other types. */
size_t fpas_number_wire_size(uint8_t type);
/* Run a numeric opcode on left and right in primitive type. Write result on success or return the
 * specific arithmetic or backend failure. */
FpasNumberStatus fpas_number_operation(uint16_t opcode, uint8_t type,
    FpasBits left, FpasBits right, FpasBits *result);
/* Convert value between supported primitive numeric type IDs source and target. Write result on
 * success, returning range or backend failure otherwise. */
FpasNumberStatus fpas_number_convert(uint8_t source, uint8_t target,
    FpasBits value, FpasBits *result);
/* Parse NUL-terminated decimal or $-prefixed hexadecimal literal text into the requested format. */
FpasNumberStatus fpas_number_parse(uint8_t type, const char *text, FpasBits *result);
/* Format a valid primitive numeric value in text. The returned string is borrowed from that buffer. */
const char *fpas_number_text(uint8_t type, FpasBits value, char text[FPAS_NUMBER_TEXT_SIZE]);

#endif
