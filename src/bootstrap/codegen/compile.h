/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_CODEGEN_COMPILE_H
#define FPAS_CODEGEN_COMPILE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ir/program.h"

/* Verified-build object bytes that the emitter links into generated executables. */
typedef struct {
    const uint8_t *bytes;
    size_t length;
} FpnObjectBytes;

/* Return the object bundle packaged with the C bootstrap: runtime objects and their import map. */
FpnObjectBytes fpn_bootstrap_objects(void);

/* Link the verified program from native_program with the borrowed runtime objects.
   Return true after publishing the executable at the new output path. */
bool fpn_compile_program(const FpasProgram *program, const char *output, FpnObjectBytes objects);

#endif
