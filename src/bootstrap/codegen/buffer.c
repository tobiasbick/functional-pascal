/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md#source-and-tests) */

#include "codegen/buffer.h"
#include "codegen/target.h"

#include <stdlib.h>
#include <string.h>

size_t fpn_append(FpnBuffer *buffer, const void *data, size_t length)
{
    size_t start = buffer->length;
    if (buffer->failed || length > FPN_LIMIT - start) {
        buffer->failed = true;
        return start;
    }
    size_t end = start + length;
    if (end > buffer->capacity) {
        size_t capacity = buffer->capacity == 0 ? FPN_PAGE : buffer->capacity * 2;
        if (capacity < end) {
            capacity = end;
        }
        uint8_t *bytes = realloc(buffer->data, capacity);
        if (bytes == NULL) {
            buffer->failed = true;
            return start;
        }
        buffer->data = bytes;
        buffer->capacity = capacity;
    }
    if (length != 0) {
        if (data == NULL) {
            memset(buffer->data + start, 0, length);
        } else {
            memcpy(buffer->data + start, data, length);
        }
    }
    buffer->length = end;
    return start;
}

void fpn_align(FpnBuffer *buffer, size_t alignment)
{
    size_t remainder = buffer->length % alignment;
    if (remainder != 0) {
        (void)fpn_append(buffer, NULL, alignment - remainder);
    }
}
