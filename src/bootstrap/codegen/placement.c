/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/work.h"

bool fpn_place_sections(FpnBuffer *buffer, FpnPlacementSection *sections, size_t count, size_t base)
{
    if (buffer->failed)
        return false;
    if (count == 0)
        return true;
    size_t end = buffer->length;
    const FpnPlacementWork work = {sections, count, buffer, base, &end};
    if (!fpn_bootstrap_placement(&work, false) ||
        end < buffer->length || end > FPN_LIMIT)
        return false;
    fpn_append(buffer, NULL, end - buffer->length);
    return !buffer->failed && fpn_bootstrap_placement(&work, true);
}

void fpn_place_symbol_cache(FpnCode *code, FpnBuffer *writable, size_t image_base)
{
    if (code->symbol_cache_count == 0) {
        return;
    }
    if (code->symbol_cache_count > FPN_LIMIT / sizeof(uint64_t)) {
        writable->failed = true;
        return;
    }
    fpn_align(writable, sizeof(uint64_t));
    code->symbol_cache = image_base + fpn_append(writable, NULL, code->symbol_cache_count * sizeof(uint64_t));
}
