/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

#include <stdint.h>

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

typedef struct {
    int32_t left;
    int32_t right;
} pair;

EXPORT int32_t ffi_features_counter = 3;
EXPORT pair ffi_features_pair = {5, 7};

EXPORT int32_t ffi_features_scale_v2(int32_t value)
{
    return 3 * value;
}

EXPORT int32_t ffi_features_total(void)
{
    return ffi_features_counter + ffi_features_pair.left + ffi_features_pair.right;
}
