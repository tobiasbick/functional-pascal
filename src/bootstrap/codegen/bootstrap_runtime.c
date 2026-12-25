/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/compile.h"

extern const uint64_t fpn_native_objects[];
extern const size_t fpn_native_objects_size;

FpnObjectBytes fpn_bootstrap_objects(void)
{
    return (FpnObjectBytes){(const uint8_t *)fpn_native_objects, fpn_native_objects_size};
}
