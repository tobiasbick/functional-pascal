/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_HOST_RESPONSE_H
#define FPAS_HOST_RESPONSE_H

#include "host/session.h"

#include <stdlib.h>
#include <string.h>

/* Owned byte buffer used to assemble a native response. */
typedef struct {
    uint8_t *bytes; /* Owned storage or NULL before allocation. */
    size_t length; /* Number of initialized bytes. */
    size_t capacity; /* Allocated byte count. */
    size_t limit; /* Maximum response bytes, with zero meaning no explicit limit. */
} FpasResponseBuffer;

/* Append length bytes from bytes to buffer. Return false at the byte limit or
   when growth fails. Release the resulting storage with free. */
static inline bool fpas_response_append(FpasResponseBuffer *buffer, const void *bytes, size_t length)
{
    if (length == 0) {
        return true;
    }
    size_t limit = buffer->limit == 0 ? SIZE_MAX : buffer->limit;
    if (length > limit - buffer->length) {
        return false;
    }
    size_t required = buffer->length + length;
    if (required > buffer->capacity) {
        size_t capacity = buffer->capacity;
        if (capacity == 0) {
            capacity = limit < 4096 ? limit : 4096;
        }
        while (capacity < required) {
            capacity = capacity <= limit / 2 ? capacity * 2 : limit;
        }
        uint8_t *storage = realloc(buffer->bytes, capacity);
        if (storage == NULL) {
            return false;
        }
        buffer->bytes = storage;
        buffer->capacity = capacity;
    }
    memcpy(buffer->bytes + buffer->length, bytes, length);
    buffer->length = required;
    return true;
}

#endif
