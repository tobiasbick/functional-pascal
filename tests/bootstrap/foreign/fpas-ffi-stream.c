/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

/*
 * Stream test library for Std.Interop.C. It copies bytes from an input buffer to an output
 * buffer through a caller-allocated struct, like a C compression stream. Mode 1 converts ASCII
 * lowercase letters to uppercase on the way.
 */

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

struct ffi_stream_state {
    int32_t mode;
    uint32_t runs;
};

typedef struct ffi_stream {
    const uint8_t *next_in;
    uint32_t avail_in;
    unsigned long total_in;
    uint8_t *next_out;
    uint32_t avail_out;
    unsigned long total_out;
    const char *message;
    struct ffi_stream_state *state;
    uint8_t tag[3];
    int32_t mode;
} ffi_stream;

enum ffi_flush { FFI_PARTIAL = 0, FFI_FINISH = 1 };

/* Prepare Stream for Mode. Size must equal sizeof(ffi_stream). Return 0 on success. */
EXPORT int32_t ffi_stream_init(ffi_stream *stream, int32_t mode, size_t size)
{
    if (stream == NULL || size != sizeof(ffi_stream)) {
        return -2;
    }
    if (mode != 0 && mode != 1) {
        stream->message = "unknown mode";
        return -3;
    }
    struct ffi_stream_state *state = malloc(sizeof *state);
    if (state == NULL) {
        stream->message = "out of memory";
        return -4;
    }
    state->mode = mode;
    state->runs = 0;
    stream->state = state;
    stream->total_in = 0;
    stream->total_out = 0;
    stream->message = NULL;
    stream->tag[0] = 'F';
    stream->tag[1] = 'F';
    stream->tag[2] = 'I';
    stream->mode = mode;
    return 0;
}

/* Copy as many bytes as both buffers allow. Return 1 when Flush is FFI_FINISH and all input is
 * consumed, 0 when more calls are needed, and a negative value on error. */
EXPORT int32_t ffi_stream_run(ffi_stream *stream, enum ffi_flush flush)
{
    if (stream == NULL || stream->state == NULL) {
        return -2;
    }
    if (stream->avail_in > 0 && stream->next_in == NULL) {
        stream->message = "missing input buffer";
        return -5;
    }
    if (stream->avail_out > 0 && stream->next_out == NULL) {
        stream->message = "missing output buffer";
        return -5;
    }
    while (stream->avail_in > 0 && stream->avail_out > 0) {
        uint8_t byte = *stream->next_in++;
        if (stream->state->mode == 1 && byte >= 'a' && byte <= 'z') {
            byte = (uint8_t)(byte - 'a' + 'A');
        }
        *stream->next_out++ = byte;
        --stream->avail_in;
        --stream->avail_out;
        ++stream->total_in;
        ++stream->total_out;
    }
    ++stream->state->runs;
    return flush == FFI_FINISH && stream->avail_in == 0 ? 1 : 0;
}

/* Release the state of Stream. Return 0 on success. */
EXPORT int32_t ffi_stream_end(ffi_stream *stream)
{
    if (stream == NULL || stream->state == NULL) {
        return -2;
    }
    free(stream->state);
    stream->state = NULL;
    return 0;
}
