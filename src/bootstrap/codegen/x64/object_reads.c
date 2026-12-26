/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-arrays.md) */

#include "codegen/x64/x64.h"
#include "runtime/layout.h"

/* ARG0 and ARG1 are low registers on both supported ABIs. The runtime packs
 * narrow arrays but always uses full words for record and variant fields. */
static void element(FpnCode *code, FpasTypeId id)
{
    uint8_t scale;
    switch (id) {
    case FPAS_TYPE_INT8: FPN_EMIT(code, 0x48, 0x0f, 0xbe); scale = 0; break;
    case FPAS_TYPE_INT16: FPN_EMIT(code, 0x48, 0x0f, 0xbf); scale = 1; break;
    case FPAS_TYPE_INT32: FPN_EMIT(code, 0x48, 0x63); scale = 2; break;
    case FPAS_TYPE_BOOLEAN:
    case FPAS_TYPE_UINT8: FPN_EMIT(code, 0x0f, 0xb6); scale = 0; break;
    case FPAS_TYPE_FLOAT16:
    case FPAS_TYPE_UINT16: FPN_EMIT(code, 0x0f, 0xb7); scale = 1; break;
    case FPAS_TYPE_CHAR:
    case FPAS_TYPE_FLOAT32:
    case FPAS_TYPE_UINT32: FPN_EMIT(code, 0x8b); scale = 2; break;
    default: FPN_EMIT(code, 0x48, 0x8b); scale = 3; break;
    }
    FPN_EMIT(code, 0x44, (uint8_t)((scale << 6) | (ARG1 << 3) | ARG0), FPN_OBJECT_FIELDS);
}

void fpn_read_object(FpnCode *code, FpnImport op, FpasTypeId storage)
{
    if (!code->direct_objects) {
        fpn_call_import(code, op);
        return;
    }
    /* Branch to the original call on null or on an unsigned bounds failure.
     * Both arguments and the source trace still describe the failing read. */
    FPN_EMIT(code, 0x48, 0x85, 0xc0 | (ARG0 << 3) | ARG0, 0x74, 0);
    size_t empty = code->file.length;
    size_t bounds = 0;
    if (op == FPN_get) {
        FPN_EMIT(code, 0x48, 0x3b, 0x40 | (ARG1 << 3) | ARG0, FPN_OBJECT_LENGTH, 0x73, 0);
        bounds = code->file.length;
        element(code, storage);
    } else if (op == FPN_tag) {
        FPN_EMIT(code, 0x8b, 0x40 | ARG0, FPN_OBJECT_TAG);
    } else {
        FPN_EMIT(code, 0x48, 0x8b, 0x40 | ARG0, FPN_OBJECT_LENGTH);
    }
    FPN_EMIT(code, 0xeb, 5); /* Skip the call rel32. */
    if (!code->file.failed) {
        code->file.data[empty - 1] = (uint8_t)(code->file.length - empty);
        if (bounds)
            code->file.data[bounds - 1] = (uint8_t)(code->file.length - bounds);
    }
    fpn_call_import(code, op);
}
