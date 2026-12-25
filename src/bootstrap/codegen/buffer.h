/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md#source-and-tests) */

#ifndef FPAS_CODEGEN_BUFFER_H
#define FPAS_CODEGEN_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Byte storage owned by the emitter. All offsets are bounded by FPN_LIMIT. */
typedef struct {
    uint8_t *data;
    size_t length, capacity;
    bool failed;
} FpnBuffer;

/* Append length bytes, or reserve zeroed bytes if data is NULL. Return the starting offset. */
size_t fpn_append(FpnBuffer *buffer, const void *data, size_t length);
/* Extend the buffer to the next boundary, filling the gap with zeros. */
void fpn_align(FpnBuffer *buffer, size_t alignment);
/* Return true after publishing buffer at a new path through a temporary file. */
bool fpn_write_executable(const char *path, const FpnBuffer *buffer);

#endif
