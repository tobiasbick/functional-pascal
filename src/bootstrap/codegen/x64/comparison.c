/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/x64/x64.h"

enum { CMP_UNKNOWN, CMP_VISITING, CMP_UNSUPPORTED, CMP_PLAIN, CMP_WITH_FLOAT, CMP_TOO_DEEP };
enum { COMPARISON_DEPTH_LIMIT = 256 };

static FpnComparison comparison(const FpnCode *code, FpasTypeId type, unsigned depth, bool *cycle);

static FpnComparison merge(FpnComparison left, FpnComparison right)
{
    if (left.kind == CMP_UNSUPPORTED || right.kind == CMP_UNSUPPORTED) return (FpnComparison){CMP_UNSUPPORTED, 0};
    if (left.kind == CMP_TOO_DEEP || right.kind == CMP_TOO_DEEP) return (FpnComparison){CMP_TOO_DEEP, 0};
    return (FpnComparison){left.kind == CMP_WITH_FLOAT || right.kind == CMP_WITH_FLOAT ? CMP_WITH_FLOAT : CMP_PLAIN,
                           left.height > right.height ? left.height : right.height};
}

static FpnComparison fields(const FpnCode *code, const FpasTypeDescriptor *layout, unsigned depth, bool *cycle)
{
    switch (layout->kind) {
    case FPAS_TYPE_KIND_C_POINTER:
        return (FpnComparison){CMP_PLAIN, 0};
    case FPAS_TYPE_KIND_ARRAY: case FPAS_TYPE_KIND_OPTION:
        return comparison(code, layout->as.element, depth + 1, cycle);
    case FPAS_TYPE_KIND_DICTIONARY: case FPAS_TYPE_KIND_RESULT: {
        FpnComparison first = comparison(code, layout->as.pair.first, depth + 1, cycle);
        return merge(first, comparison(code, layout->as.pair.second, depth + 1, cycle));
    }
    case FPAS_TYPE_KIND_RECORD: case FPAS_TYPE_KIND_ENUM: {
        if (fpas_owned_record(layout)) return (FpnComparison){CMP_UNSUPPORTED, 0};
        FpnComparison result = {CMP_PLAIN, 0};
        for (uint32_t tag = 0; tag < (layout->kind == FPAS_TYPE_KIND_RECORD ? 1u : fpas_variant_count(layout)); ++tag) {
            for (uint32_t i = 0; i < fpas_field_count(layout, tag); ++i) {
                result = merge(result, comparison(code, fpas_slot_type(layout, tag, i), depth + 1, cycle));
                if (result.kind == CMP_UNSUPPORTED) return result;
            }
        }
        return result;
    }
    default:
        return (FpnComparison){CMP_UNSUPPORTED, 0};
    }
}

static FpnComparison comparison(const FpnCode *code, FpasTypeId type, unsigned depth, bool *cycle)
{
    type = fpn_storage_type(code, type);
    if (fpn_word_float(type)) return (FpnComparison){CMP_WITH_FLOAT, 0};
    if (type == FPAS_TYPE_BOOLEAN || type == FPAS_TYPE_STRING || type == FPAS_TYPE_ADDRESS ||
        type == FPAS_TYPE_CHAR ||
        fpn_integer_type(type) || fpn_boxed_type(type)) return (FpnComparison){CMP_PLAIN, 0};
    const FpasTypeDescriptor *layout = fpn_type(code, type);
    if (layout == NULL) return (FpnComparison){CMP_UNSUPPORTED, 0};
    FpnComparison *cached = &code->comparison_kinds[type - FPAS_FIRST_DESCRIPTOR];
    if (depth >= COMPARISON_DEPTH_LIMIT || depth + cached->height > COMPARISON_DEPTH_LIMIT) {
        return (FpnComparison){CMP_TOO_DEEP, 0};
    }
    if (cached->kind == CMP_VISITING) {
        *cycle = true;
        return (FpnComparison){CMP_PLAIN, 0};
    }
    if (cached->kind != CMP_UNKNOWN) return *cached;
    cached->kind = CMP_VISITING;
    FpnComparison result = fields(code, layout, depth, cycle);
    if (result.kind == CMP_TOO_DEEP) {
        cached->kind = CMP_UNKNOWN;
        return result;
    }
    if (result.kind != CMP_UNSUPPORTED) ++result.height;
    *cached = *cycle ? (FpnComparison){0} : result;
    return result;
}

static FpnComparison classify(const FpnCode *code, FpasTypeId type)
{
    bool cycle = false;
    FpnComparison result = comparison(code, type, 0, &cycle);
    if (cycle && result.kind != CMP_TOO_DEEP) {
        FpasTypeId stored = fpn_storage_type(code, type);
        code->comparison_kinds[stored - FPAS_FIRST_DESCRIPTOR] = result;
    }
    return result;
}

bool fpn_comparable(const FpnCode *code, FpasTypeId type)
{
    FpnComparison result = classify(code, type);
    return result.kind == CMP_PLAIN || result.kind == CMP_WITH_FLOAT;
}

bool fpn_float_array(const FpnCode *code, const FpasTypeDescriptor *layout)
{
    return layout != NULL && layout->kind == FPAS_TYPE_KIND_ARRAY &&
           fpn_storage_type(code, layout->as.element) == FPAS_TYPE_FLOAT64;
}

FpasTypeId fpn_comparison_root(const FpnCode *code, const FpasFunction *function, FpasInstruction op)
{
    FpasTypeId root;
    if (op.opcode == FPAS_OP_MAKE_AGGREGATE) {
        const FpasTypeDescriptor *type = fpn_type(code, function->register_types[op.a]);
        if (type == NULL || type->kind != FPAS_TYPE_KIND_DICTIONARY) return FPAS_NONE;
        root = type->as.pair.first;
    } else if (op.opcode == FPAS_OP_CONTAINS) {
        const FpasTypeDescriptor *type = fpn_type(code, fpn_storage_type(code, function->register_types[op.b]));
        if (type == NULL || type->kind != FPAS_TYPE_KIND_ARRAY) return FPAS_NONE;
        root = function->register_types[op.c];
    } else if (op.opcode == FPAS_OP_COMPARE) {
        root = fpn_storage_type(code, function->register_types[op.b]);
        if (fpn_float_array(code, fpn_type(code, root))) return FPAS_NONE;
    } else {
        return FPAS_NONE;
    }
    root = fpn_storage_type(code, root);
    return root >= FPAS_FIRST_DESCRIPTOR && classify(code, root).kind == CMP_WITH_FLOAT ? root : FPAS_NONE;
}
