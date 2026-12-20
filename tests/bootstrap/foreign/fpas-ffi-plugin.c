/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

#include <stdint.h>

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

EXPORT int32_t ffi_plugin_init(int32_t version)
{
    return version + 41;
}
