/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/work.h"

#include <string.h>

static size_t destination(const FpnFixupWork *work, const FpnFixup *fixup)
{
    size_t index = fixup->index;
    switch (fixup->target) {
    case FPN_FUNCTION: return work->base + work->functions[index];
    case FPN_INSTRUCTION: return work->base + work->instructions[index];
    case FPN_IMPORT:
        return work->overrides[index] == SIZE_MAX ? work->imports[index] : work->base + work->overrides[index];
    case FPN_PLATFORM_SYMBOL: {
        const uint8_t *slot = (const uint8_t *)work->platform_slots + index * work->platform_stride;
        size_t value;
        memcpy(&value, slot, sizeof(value));
        return value;
    }
    case FPN_OBJECT_BUNDLE: return work->base + work->object_offset;
    case FPN_DATA: return work->base + index;
    case FPN_RUNTIME_HOOK: return work->hooks[index] == SIZE_MAX ? SIZE_MAX : work->base + work->hooks[index];
    case FPN_CALLBACK: return work->base + work->callbacks[index];
    case FPN_SYMBOL_CACHE: return work->symbol_cache + index * 8;
    case FPN_GLOBAL_DATA: return work->global_data + index;
    default: return SIZE_MAX;
    }
}

bool fpn_bootstrap_fixups(const FpnFixupWork *work)
{
    for (size_t i = 0; i < work->count; ++i) {
        const FpnFixup *fixup = &work->fixups[i];
        uint8_t *output = work->image + fixup->offset;
        if (fixup->target == FPN_FUNCTION_OFFSET) {
            int64_t delta = (int64_t)work->functions[fixup->index] - (int64_t)fixup->offset;
            memcpy(output, &delta, sizeof(delta));
            continue;
        }
        size_t target = destination(work, fixup);
        if (target == SIZE_MAX || ((fixup->target == FPN_IMPORT || fixup->target == FPN_PLATFORM_SYMBOL) && target == 0))
            return false;
        int64_t delta = (int64_t)target - (int64_t)(work->base + fixup->offset + 4);
        if (delta < INT32_MIN || delta > INT32_MAX)
            return false;
        int32_t displacement = (int32_t)delta;
        memcpy(output, &displacement, sizeof(displacement));
    }
    return true;
}
