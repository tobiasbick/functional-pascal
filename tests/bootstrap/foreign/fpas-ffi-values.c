/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

/*
 * Call-boundary test library for Std.Interop.C. It exercises strings, output parameters,
 * non-finite floats, and saved OS error codes.
 */

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#include <windows.h>
#else
#define EXPORT
#include <errno.h>
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static float float_from_bits(uint32_t bits)
{
    float value = 0.0f;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static uint32_t float_to_bits(float value)
{
    uint32_t bits = 0;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static double double_from_bits(uint64_t bits)
{
    double value = 0.0;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static uint64_t double_to_bits(double value)
{
    uint64_t bits = 0;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

/* Return static, empty, UTF-8, NULL, or invalid UTF-8 strings by kind. */
EXPORT const char *ffi_values_static_string(int32_t kind)
{
    static const char utf8_text[] = "Gr\xC3\xBC\xC3\x9F""e \xF0\x9F\x9A\x80";
    static const unsigned char invalid_utf8[] = {'o', 'k', 0xFFu, 0xFEu, 0u};
    switch (kind) {
    case 0: return "static-hello";
    case 1: return "";
    case 2: return utf8_text;
    case 3: return NULL;
    case 4: return (const char *)invalid_utf8;
    default: return NULL;
    }
}

/* Return -1 for NULL, otherwise the byte length of text. */
EXPORT int32_t ffi_values_optional_in(const char *text)
{
    if (text == NULL) {
        return -1;
    }
    size_t len = strlen(text);
    return len > 2147483647u ? -2 : (int32_t)len;
}

struct ffi_values_text_fields {
    const char *title;
    const char *hint;
};

static struct ffi_values_text_fields retained_text;

/* Copy the field pointers. The caller owns the strings until it clears or replaces them. */
EXPORT void ffi_values_set_text_fields(const struct ffi_values_text_fields *fields)
{
    if (fields == NULL) {
        retained_text.title = NULL;
        retained_text.hint = NULL;
    } else {
        retained_text = *fields;
    }
}

/* Return the borrowed title for the current text fields. */
EXPORT const char *ffi_values_retained_title(void)
{
    return retained_text.title;
}

/* Return the borrowed hint for the current text fields. */
EXPORT const char *ffi_values_retained_hint(void)
{
    return retained_text.hint;
}

/* Return a heap-allocated description string that the caller frees with ffi_values_free. */
EXPORT char *ffi_values_describe(int32_t value)
{
    char *buffer = malloc(64);
    if (buffer == NULL) {
        return NULL;
    }
    int written = snprintf(buffer, 64, "value=%d", value);
    if (written < 0 || written >= 64) {
        free(buffer);
        return NULL;
    }
    return buffer;
}

/* Release a string returned by ffi_values_describe. */
EXPORT void ffi_values_free(char *text)
{
    free(text);
}

/* Return a pointer to UTF-8 bytes that contain an embedded NUL, or invalid UTF-8 when invalid != 0. */
EXPORT const char *ffi_values_raw_bytes(int32_t invalid, size_t *out_len)
{
    static const char with_nul[] = {'a', 'b', '\0', 'c', 'd'};
    static const unsigned char bad_bytes[] = {'a', 0xC3u, 0x28u};
    if (invalid != 0) {
        if (out_len != NULL) {
            *out_len = sizeof bad_bytes;
        }
        return (const char *)bad_bytes;
    }
    if (out_len != NULL) {
        *out_len = sizeof with_nul;
    }
    return with_nul;
}

/* Uppercase ASCII letters in a NUL-terminated caller buffer up to capacity bytes. */
EXPORT int32_t ffi_values_uppercase(char *buffer, size_t capacity)
{
    if (buffer == NULL || capacity == 0) {
        return -1;
    }
    size_t count = 0;
    while (count < capacity && buffer[count] != '\0') {
        if (buffer[count] >= 'a' && buffer[count] <= 'z') {
            buffer[count] = (char)(buffer[count] - 'a' + 'A');
        }
        ++count;
    }
    return (int32_t)count;
}

/* Fill every byte of buffer with 'A' so it has no terminating NUL. */
EXPORT void ffi_values_fill_no_nul(char *buffer, size_t capacity)
{
    if (buffer != NULL && capacity > 0) {
        memset(buffer, 'A', capacity);
    }
}

struct ffi_values_handle {
    char error[64];
};

/* Allocate a handle that stores its last error message. */
EXPORT struct ffi_values_handle *ffi_values_handle_open(void)
{
    struct ffi_values_handle *handle = malloc(sizeof *handle);
    if (handle != NULL) {
        memcpy(handle->error, "ok", 3);
    }
    return handle;
}

/* Record an error message on handle. */
EXPORT void ffi_values_handle_fail(struct ffi_values_handle *handle, int32_t code)
{
    if (handle != NULL) {
        (void)snprintf(handle->error, sizeof handle->error, "handle-error-%d", code);
    }
}

/* Return the borrowed error message stored on handle. */
EXPORT const char *ffi_values_handle_error(const struct ffi_values_handle *handle)
{
    return handle == NULL ? NULL : handle->error;
}

/* Release a handle from ffi_values_handle_open. */
EXPORT void ffi_values_handle_close(struct ffi_values_handle *handle)
{
    free(handle);
}

/* Wide string helpers. Windows uses UTF-16 wchar_t; Linux uses UTF-32 wchar_t. */
EXPORT const wchar_t *ffi_values_wide_static(int32_t kind)
{
#ifdef _WIN32
    static const wchar_t wide_ok[] = {
        0x0047, 0x0072, 0x00FC, 0x00DF, 0x0065, 0x0020, 0xD83D, 0xDE80, 0x0000
    };
    static const wchar_t wide_empty[] = {0x0000};
    static const wchar_t bad_high[] = {0x0041, 0xD800, 0x0042, 0x0000};
    static const wchar_t bad_low[] = {0x0041, 0xDC00, 0x0000};
#else
    static const wchar_t wide_ok[] = {0x0047, 0x0072, 0x00FC, 0x00DF, 0x0065, 0x0020, 0x1F680, 0};
    static const wchar_t wide_empty[] = {0};
    static const wchar_t bad_high[] = {0x0041, 0xD800, 0x0042, 0};
    static const wchar_t bad_low[] = {0x0041, 0x110000, 0};
#endif
    switch (kind) {
    case 0: return wide_ok;
    case 1: return wide_empty;
    case 2: return NULL;
    case 3: return bad_high;
    case 4: return bad_low;
    default: return NULL;
    }
}

#ifdef _WIN32
static wchar_t wide_echo_buffer[256];

/* Copy input into a static wide buffer and return it, or return NULL for NULL input. */
EXPORT const wchar_t *ffi_values_wide_echo(const wchar_t *input)
{
    if (input == NULL) {
        return NULL;
    }
    size_t i = 0;
    while (i + 1 < 256 && input[i] != 0) {
        wide_echo_buffer[i] = input[i];
        ++i;
    }
    wide_echo_buffer[i] = 0;
    return wide_echo_buffer;
}

/* Sum the UTF-16 code unit counts of five optional wide strings (exercises stack-spilled arg). */
EXPORT int32_t ffi_values_wide_sum5(
    const wchar_t *a,
    const wchar_t *b,
    const wchar_t *c,
    const wchar_t *d,
    const wchar_t *e
)
{
    const wchar_t *items[5] = {a, b, c, d, e};
    int32_t total = 0;
    for (int i = 0; i < 5; ++i) {
        if (items[i] == NULL) {
            continue;
        }
        size_t len = 0;
        while (items[i][len] != 0) {
            ++len;
        }
        total += (int32_t)len;
    }
    return total;
}
#endif

/* Copy up to *target_length bytes from source into target and write the copied length back. */
EXPORT int32_t ffi_values_copy(
    uint8_t *target,
    unsigned long *target_length,
    const uint8_t *source,
    unsigned long source_length
)
{
    if (target == NULL || target_length == NULL || source == NULL) {
        return -1;
    }
    unsigned long count = source_length < *target_length ? source_length : *target_length;
    if (count > 0) {
        memcpy(target, source, (size_t)count);
    }
    *target_length = count;
    return 0;
}

typedef struct ffi_values_pair {
    int32_t left;
    uint16_t right;
    uint8_t tags[4];
} ffi_values_pair;

enum ffi_values_mode { FFI_MODE_OFF = 0, FFI_MODE_FAST = 3, FFI_MODE_FULL = 7 };

/* Update scalar, enum, pointer, array, and struct var output parameters. */
EXPORT void ffi_values_out_scalars(
    int8_t *i8,
    int16_t *i16,
    int32_t *i32,
    int64_t *i64,
    uint8_t *u8,
    uint16_t *u16,
    uint32_t *u32,
    uint64_t *u64,
    float *f32,
    double *f64,
    bool *flag
)
{
    *i8 = (int8_t)(*i8 - 5);
    *i16 = (int16_t)(*i16 + 100);
    *i32 = *i32 * 2;
    *i64 = *i64 + 10000000000LL;
    *u8 = (uint8_t)(*u8 + 3);
    *u16 = (uint16_t)(*u16 + 500);
    *u32 = *u32 + 70000u;
    *u64 = *u64 + 9000000000ULL;
    *f32 = *f32 + 0.5f;
    *f64 = *f64 * 2.0;
    *flag = !(*flag);
}

EXPORT void ffi_values_out_more(
    char *ch,
    long *lng,
    unsigned long *ulng,
    size_t *sz,
    ptrdiff_t *diff,
    wchar_t *wch,
    enum ffi_values_mode *mode,
    uint8_t **ptr,
    uint8_t **opt_ptr,
    uint8_t fixed[4],
    ffi_values_pair *pair
)
{
    *ch = (char)(*ch + 1);
    *lng = *lng - 10;
    *ulng = *ulng + 20;
    *sz = *sz + 30;
    *diff = *diff - 40;
    *wch = (wchar_t)(*wch + 2);
    *mode = *mode == FFI_MODE_OFF ? FFI_MODE_FAST : FFI_MODE_FULL;
    *ptr = *ptr + 1;
    *opt_ptr = *opt_ptr == NULL ? *ptr : NULL;
    for (int i = 0; i < 4; ++i) {
        fixed[i] = (uint8_t)(fixed[i] + 10);
    }
    pair->left += 11;
    pair->right = (uint16_t)(pair->right + 22);
    pair->tags[0] = 9;
    pair->tags[3] = 4;
}

/* Write invalid _Bool, enum, or non-finite float values through an output parameter. */
EXPORT void ffi_values_out_bad_bool(uint8_t *flag)
{
    *flag = 2;
}

EXPORT void ffi_values_out_bad_enum(int32_t *mode)
{
    *mode = 99;
}

EXPORT void ffi_values_out_nan64(double *value)
{
    *value = double_from_bits(UINT64_C(0x7ff8000000000000));
}

/* Return special IEEE 754 binary32 values: 0=1.5, 1=-0.0, 2=+inf, 3=-inf, 4=NaN. */
EXPORT float ffi_values_float32_special(int32_t kind)
{
    switch (kind) {
    case 0: return 1.5f;
    case 1: return float_from_bits(UINT32_C(0x80000000));
    case 2: return float_from_bits(UINT32_C(0x7f800000));
    case 3: return float_from_bits(UINT32_C(0xff800000));
    default: return float_from_bits(UINT32_C(0x7fc00001));
    }
}

/* Return special IEEE 754 binary64 values: 0=-2.5, 1=-0.0, 2=+inf, 3=-inf, 4=NaN. */
EXPORT double ffi_values_float64_special(int32_t kind)
{
    switch (kind) {
    case 0: return -2.5;
    case 1: return double_from_bits(UINT64_C(0x8000000000000000));
    case 2: return double_from_bits(UINT64_C(0x7ff0000000000000));
    case 3: return double_from_bits(UINT64_C(0xfff0000000000000));
    default: return double_from_bits(UINT64_C(0x7ff8000000000001));
    }
}

/* Classify a float received in an XMM register: 0=finite, 1=-0.0, 2=+inf, 3=-inf, 4=NaN. */
EXPORT int32_t ffi_values_float32_classify(float value)
{
    uint32_t bits = float_to_bits(value);
    if (bits == UINT32_C(0x80000000)) {
        return 1;
    }
    if (bits == UINT32_C(0x7f800000)) {
        return 2;
    }
    if (bits == UINT32_C(0xff800000)) {
        return 3;
    }
    if ((bits & UINT32_C(0x7f800000)) == UINT32_C(0x7f800000)) {
        return 4;
    }
    return 0;
}

/* Classify a double received in an XMM register: 0=finite, 1=-0.0, 2=+inf, 3=-inf, 4=NaN. */
EXPORT int32_t ffi_values_float64_classify(double value)
{
    uint64_t bits = double_to_bits(value);
    if (bits == UINT64_C(0x8000000000000000)) {
        return 1;
    }
    if (bits == UINT64_C(0x7ff0000000000000)) {
        return 2;
    }
    if (bits == UINT64_C(0xfff0000000000000)) {
        return 3;
    }
    if ((bits & UINT64_C(0x7ff0000000000000)) == UINT64_C(0x7ff0000000000000)) {
        return 4;
    }
    return 0;
}

/* Return 7 for "known". For any other name, set the OS error code and return -1. */
EXPORT int32_t ffi_values_open(const char *name)
{
    if (name != NULL && strcmp(name, "known") == 0) {
#ifdef _WIN32
        SetLastError(0);
#else
        errno = 0;
#endif
        return 7;
    }
#ifdef _WIN32
    SetLastError(5); /* ERROR_ACCESS_DENIED */
#else
    errno = 2; /* ENOENT */
#endif
    return -1;
}

/* Set the OS error code to code and return code as double (tests float return + SaveError). */
EXPORT double ffi_values_set_error_double(int32_t code)
{
#ifdef _WIN32
    SetLastError((DWORD)code);
#else
    errno = code;
#endif
    return (double)code + 0.25;
}
