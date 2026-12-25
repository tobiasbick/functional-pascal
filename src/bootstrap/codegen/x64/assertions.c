/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md#runtime-diagnostics) */

#include "codegen/x64/x64.h"

#include <stdlib.h>

static void word(FpnCode *code, uint32_t value)
{
    fpn_append(&code->file, &value, sizeof(value));
}

static void fields(FpnCode *code, const FpasField *members, uint32_t count)
{
    word(code, count);
    for (uint32_t i = 0; i < count; ++i) {
        if (members[i].name < code->program->string_count) {
            fpn_relative(code, FPN_DATA, code->strings[members[i].name]);
        } else {
            word(code, 0);
        }
        word(code, members[i].type);
    }
}

static void layout(FpnCode *code, const FpasTypeDescriptor *type)
{
    word(code, type->kind);
    switch (type->kind) {
    case FPAS_TYPE_KIND_DISTINCT: word(code, type->as.distinct.base); break;
    case FPAS_TYPE_KIND_ARRAY: case FPAS_TYPE_KIND_OPTION: word(code, type->as.element); break;
    case FPAS_TYPE_KIND_DICTIONARY: case FPAS_TYPE_KIND_RESULT:
        word(code, type->as.pair.first);
        word(code, type->as.pair.second);
        break;
    case FPAS_TYPE_KIND_RECORD:
        fields(code, type->as.record.fields, type->as.record.field_count);
        break;
    case FPAS_TYPE_KIND_ENUM:
        for (uint32_t i = 0; i < type->as.sum.count; ++i) {
            const FpasVariant *variant = &type->as.sum.variants[i];
            fpn_relative(code, FPN_DATA, code->strings[variant->name]);
            fields(code, variant->fields, variant->field_count);
        }
        break;
    default: break;
    }
}

bool fpn_assertion_layouts(FpnCode *code, const bool *reachable)
{
    const FpasProgram *program = code->program;
    bool assertions = false, comparisons = false;
    if (program->type_count > 0) {
        code->comparison_kinds = calloc(program->type_count, sizeof(*code->comparison_kinds));
        if (code->comparison_kinds == NULL) return false;
    }
    for (size_t i = 0; !comparisons && i < program->function_count; ++i) {
        if (!reachable[i]) continue;
        const FpasFunction *function = &program->functions[i];
        for (uint32_t j = 0; j < function->instruction_count; ++j) {
            const FpasInstruction op = program->instructions[function->first_instruction + j];
            if (op.opcode == FPAS_OP_RAISE && op.b == FPAS_ASSERTION_FAILURE &&
                function->register_types[op.a] != FPAS_TYPE_STRING) {
                assertions = true;
            }
            if (fpn_comparison_root(code, function, op) != FPAS_NONE) {
                comparisons = true;
                break;
            }
        }
    }
    if (!assertions && !comparisons) return true;
    size_t *offsets = calloc(program->type_count, sizeof(*offsets));
    if (offsets == NULL) return false;
    fpn_align(&code->file, _Alignof(int32_t));
    for (size_t i = 0; i < program->type_count; ++i) {
        offsets[i] = code->file.length;
        layout(code, &program->types[i]);
    }
    code->assertion_layouts = code->file.length;
    for (size_t i = 0; i < program->type_count; ++i) fpn_relative(code, FPN_DATA, offsets[i]);
    if (comparisons) {
        code->comparison_layouts = code->file.length;
        for (size_t i = 0; i < program->type_count; ++i) {
            fpn_relative(code, FPN_DATA, code->assertion_layouts);
            word(code, (uint32_t)(FPAS_FIRST_DESCRIPTOR + i));
        }
    }
    free(offsets);
    return !code->file.failed;
}
