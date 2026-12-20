/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define EXPORT __declspec(dllexport)
#else
#include <pthread.h>
#define EXPORT
#endif

typedef const char *(*ReadText)(double, const char *, int32_t *);
typedef int64_t (*Sum)(int8_t, int64_t, int64_t, int64_t, int64_t, int64_t, int16_t);
typedef int32_t (*Compare)(const void *, const void *);
typedef int32_t (*Visit)(void *, int64_t);
typedef float (*Convert)(double, void *, const char *, float, int32_t *, const char *);
typedef double (*RawFloat)(float, double);
typedef const char *(*ReturnText)(const char *);

static Visit registered;
static void *registered_context;

static const char *read_text(double value, const char *text, int32_t *count)
{
    if (value != 1.5 || !text || !count)
        return NULL;
    *count += 7;
    return text[0] == 'h' ? "hello" : NULL;
}

/* Return a function pointer with mixed argument classes and a writable argument. */
EXPORT ReadText ffi_callbacks_read(void)
{
    return read_text;
}

/* Pass narrow, register, and stack arguments to the same callback. */
EXPORT int64_t ffi_callbacks_sum(uintptr_t address)
{
    Sum sum = (Sum)address;
    return sum(-10, 20, 30, 40, 50, 60, -70);
}

/* Sort items through the supplied C comparison routine. */
EXPORT void ffi_callbacks_sort(void *items, size_t count, size_t width, Compare order)
{
    qsort(items, count, width, order);
}

/* Call a callback with a mixture of float, reference, nullable and text arguments. */
EXPORT float ffi_callbacks_convert(Convert convert)
{
    int32_t count = 7;
    float result = convert(2.5, NULL, "hello", 3.75f, &count, NULL);
    return count == 11 ? result : -1.0f;
}

/* Preserve the binary32 infinity and binary64 NaN payload across the C ABI. */
EXPORT uint64_t ffi_callbacks_raw_float(RawFloat callback)
{
    uint32_t first = UINT32_C(0xff800000);
    uint64_t second = UINT64_C(0x7ff8000000000032);
    float infinity;
    double nan;
    memcpy(&infinity, &first, sizeof(infinity));
    memcpy(&nan, &second, sizeof(nan));
    double result = callback(infinity, nan);
    uint64_t bits;
    memcpy(&bits, &result, sizeof(bits));
    return bits;
}

/* Accept a returned C text pointer and check that its storage is still valid. */
EXPORT int32_t ffi_callbacks_return_text(ReturnText callback)
{
    static const char message[] = "callback text";
    const char *result = callback(message);
    return result && strcmp(result, message) == 0;
}

/* Retain the callback and its context until the next registration. */
EXPORT void ffi_callbacks_register(Visit callback, void *context)
{
    registered = callback;
    registered_context = context;
}

/* Call the retained callback, if present, with Row. */
EXPORT int32_t ffi_callbacks_pump(int64_t row)
{
    return registered ? registered(registered_context, row) : -1;
}

#ifdef _WIN32
static DWORD WINAPI on_thread(LPVOID context)
#else
static void *on_thread(void *context)
#endif
{
    (void)context;
    (void)ffi_callbacks_pump(4);
    return 0;
}

/* Request a callback on a C-created OS thread. */
EXPORT int32_t ffi_callbacks_on_thread(void)
{
#ifdef _WIN32
    HANDLE worker = CreateThread(NULL, 0, on_thread, NULL, 0, NULL);
    if (!worker)
        return -1;
    DWORD status = WaitForSingleObject(worker, INFINITE);
    BOOL closed = CloseHandle(worker);
    return status == WAIT_OBJECT_0 && closed ? 0 : -1;
#else
    pthread_t worker;
    if (pthread_create(&worker, NULL, on_thread, NULL) != 0)
        return -1;
    return pthread_join(worker, NULL) == 0 ? 0 : -1;
#endif
}
