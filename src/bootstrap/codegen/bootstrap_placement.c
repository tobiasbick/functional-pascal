/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/work.h"

#include <string.h>

bool fpn_bootstrap_placement(const FpnPlacementWork *work, bool write)
{
    size_t end = work->buffer->length;
    for (size_t i = 0; i < work->count; ++i) {
        FpnPlacementSection *section = &work->sections[i];
        if (write) {
            if (section->offset > end || section->size > end - section->offset)
                return false;
            if (section->bytes != NULL && section->size != 0)
                memcpy(work->buffer->data + section->offset, section->bytes, section->size);
            continue;
        }
        if (section->alignment == 0 || section->alignment > FPN_LIMIT)
            return false;
        size_t padding = (section->alignment - end % section->alignment) % section->alignment;
        if (padding > FPN_LIMIT - end || section->size > FPN_LIMIT - end - padding)
            return false;
        end += padding;
        section->offset = end;
        if (section->file_offset != NULL)
            *section->file_offset = end;
        if (section->rva != NULL)
            *section->rva = (uint32_t)(work->base + end);
        end += section->size;
    }
    *work->end = end;
    return true;
}
