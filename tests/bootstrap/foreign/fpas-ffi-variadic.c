/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

typedef struct {
    double amount;
    int32_t count;
} reading;

EXPORT int32_t ffi_variadic_format(char *target, size_t capacity, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int result = vsnprintf(target, capacity, format, arguments);
    va_end(arguments);
#ifdef _WIN32
    SetLastError(17);
#else
    errno = 17;
#endif
    return result;
}

EXPORT uint32_t ffi_variadic_read(double initial, const char *types, ...)
{
    uint32_t matches = initial == 7.5 ? 1u : 0u;
    va_list arguments;
    va_start(arguments, types);
    for (unsigned index = 0; types[index] && index < 31; ++index) {
        int match = 0;
        switch (types[index]) {
        case 'b': match = va_arg(arguments, int) == -12; break;
        case 'h': match = va_arg(arguments, int) == -23000; break;
        case 'B': match = va_arg(arguments, int) == 251; break;
        case 'H': match = va_arg(arguments, int) == 65000; break;
        case '?': match = va_arg(arguments, int) == 1; break;
        case 'f': match = va_arg(arguments, double) == 1.25; break;
        case 'd': match = va_arg(arguments, double) == 4.5; break;
        case 's': {
            const char *value = va_arg(arguments, const char *);
            match = value && strcmp(value, "text") == 0;
            break;
        }
        case 'n': match = va_arg(arguments, const char *) == NULL; break;
        case 'r': {
            reading value = va_arg(arguments, reading);
            match = value.amount == 2.5 && value.count == 15;
            break;
        }
        }
        if (match)
            matches |= UINT32_C(2) << index;
    }
    va_end(arguments);
    return matches;
}
