/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "analysis/analysis.h"
#include "diagnostic_codes.h"
#include "ir/verify/verify.h"

#include <string.h>

static FpasField *members(Compiler *c, const Field *source, Id count)
{
    FpasField *result = allocate(c, count, sizeof(*result));
    for (Id i = 0; i < count; ++i)
        result[i] = (FpasField){source[i].name, canonical_type(c, source[i].type)};
    return result;
}

static FpasTypeDescriptor layout(Compiler *c, const Type *source)
{
    FpasTypeDescriptor result = {.kind = source->kind};
    Id count = source->fields.count;
    switch (source->kind) {
    case TY_ARRAY: case TY_OPTION: case TY_CPOINTER:
        result.as.element = canonical_type(c, source->first);
        break;
    case TY_OPAQUE:
        result.as.opaque_name = source->name;
        break;
    case TY_DICT: case TY_RESULT:
        result.as.pair.first = canonical_type(c, source->first);
        result.as.pair.second = canonical_type(c, source->second);
        break;
    case TY_RECORD:
        result.as.record.name = source->name;
        result.as.record.field_count = count;
        result.as.record.release_index = source->release;
        result.as.record.fields = members(c, source->fields.data, count);
        break;
    case TY_ENUM:
        result.as.sum.name = source->name;
        result.as.sum.flavor = source->error ? 2 : source->payload ? 1 : 0;
        result.as.sum.count = source->variants.count;
        result.as.sum.variants = allocate(c, source->variants.count, sizeof(*result.as.sum.variants));
        for (Id i = 0; i < source->variants.count; ++i) {
            const Variant *variant = &source->variants.data[i];
            result.as.sum.variants[i] = (FpasVariant){.name = variant->name, .field_count = variant->fields.count,
                .ordinal = result.as.sum.flavor == 0 ? variant->ordinal : 0, .message = variant->message,
                .fields = members(c, variant->fields.data, variant->fields.count)};
        }
        break;
    case TY_CALL: {
        FpasTypeId *types = allocate(c, count, sizeof(*types));
        uint8_t *modes = allocate(c, count, sizeof(*modes));
        for (Id i = 0; i < count; ++i) {
            types[i] = canonical_type(c, source->fields.data[i].type);
            Field field = source->fields.data[i];
            modes[i] = field.resource ? FPAS_MODE_RESOURCE : field.borrow ? FPAS_MODE_VAR : FPAS_MODE_VALUE;
        }
        result.as.callable = (FpasSignature){canonical_type(c, source->first), count, types, modes};
        break;
    }
    case TY_DISTINCT:
        result.as.distinct.name = source->name;
        result.as.distinct.base = source->first;
        break;
    case TY_SUBRANGE:
        result.as.subrange.name = source->name;
        result.as.subrange.low = source->low;
        result.as.subrange.high = source->high;
        break;
    default:
        fail(c, (Position){0}, "Unknown bootstrap type");
    }
    return result;
}

FpasProgram native_program(Compiler *c)
{
    Id instruction_count = 0;
    FpasFunction *functions = allocate(c, c->functions.count, sizeof(*functions));
    for (Id i = 0; i < c->functions.count; ++i) {
        const Function *fn = c->functions.data[i];
        Id captures = 0;
        for (Id j = 0; j < fn->captures.count; ++j)
            captures += !fn->captures.data[j].unavailable;
        if (fn->code.count > UINT32_MAX - instruction_count)
            fail(c, (Position){0}, "Too many bootstrap instructions");
        FpasTypeId *registers = allocate(c, fn->registers.count, sizeof(*registers));
        for (Id j = 0; j < fn->registers.count; ++j)
            registers[j] = canonical_type(c, fn->registers.data[j]);
        functions[i] = (FpasFunction){.name = fn->name,
            .signature = canonical_type(c, fn->type) - FPAS_FIRST_DESCRIPTOR,
            .first_instruction = instruction_count,
            .instruction_count = fn->code.count, .register_count = fn->registers.count,
            .register_types = registers, .register_roles = fn->roles.data, .capture_count = captures,
            .flags = fn->runtime_flags};
        instruction_count += fn->code.count;
    }
    FpasInstruction *instructions = allocate(c, instruction_count, sizeof(*instructions));
    for (Id i = 0; i < c->functions.count; ++i) {
        const Function *fn = c->functions.data[i];
        if (fn->code.count != 0)
            memcpy(instructions + functions[i].first_instruction, fn->code.data, fn->code.count * sizeof(*instructions));
    }
    FpasTypeDescriptor *types = allocate(c, c->types.count, sizeof(*types));
    for (Id i = 0; i < c->types.count; ++i)
        types[i] = layout(c, c->types.data[i]);
    FpasGlobal *globals = allocate(c, c->globals.count, sizeof(*globals));
    for (Id i = 0; i < c->globals.count; ++i) {
        const Global *item = c->globals.data[i];
        globals[i] = (FpasGlobal){.name = item->name, .type = canonical_type(c, item->type), .initializer = item->initializer,
                                   .mutable = item->mutable};
    }
    FpasImport *imports = allocate(c, c->imports.count, sizeof(*imports));
    for (Id i = 0; i < c->imports.count; ++i) {
        imports[i] = c->imports.data[i];
        imports[i].signature = canonical_type(c, imports[i].signature) - FPAS_FIRST_DESCRIPTOR;
    }
    Id file_count = 0;
    for (Id i = 0; i < c->libraries.count; ++i) {
        const CLibrary *library = &c->libraries.data[i];
        if (library->files.count > UINT32_MAX - file_count)
            fail(c, library->pos, "Too many bootstrap C library files");
        file_count += library->files.count;
    }
    FpasCFile *files = allocate(c, file_count, sizeof(*files));
    FpasCLibrary *libraries = allocate(c, c->libraries.count, sizeof(*libraries));
    Id cursor = 0;
    for (Id i = 0; i < c->libraries.count; ++i) {
        const CLibrary *library = &c->libraries.data[i];
        for (Id j = 0; j < library->files.count; ++j)
            files[cursor + j] = (FpasCFile){library->files.data[j].os, library->files.data[j].file};
        libraries[i] = (FpasCLibrary){library->name, library->files.count, files + cursor};
        cursor += library->files.count;
    }
    FpasCImport *c_imports = allocate(c, c->c_imports.count, sizeof(*c_imports));
    for (Id i = 0; i < c->c_imports.count; ++i) {
        CImport item = c->c_imports.data[i];
        c_imports[i] = (FpasCImport){item.library, item.symbol, canonical_type(c, item.signature) - FPAS_FIRST_DESCRIPTOR,
                                     worker_math_import(c, item)};
    }
    FpasProgram program = {.instructions = instructions, .instruction_count = instruction_count,
        .constants = c->constants.data, .constant_count = c->constants.count,
        .functions = functions, .function_count = c->functions.count,
        .globals = globals, .global_count = c->globals.count,
        .imports = imports, .import_count = c->imports.count,
        .c_libraries = libraries, .c_library_count = c->libraries.count,
        .c_imports = c_imports, .c_import_count = c->c_imports.count,
        .graphs = c->graphs.data, .graph_count = c->graphs.count,
        .types = types, .type_count = c->types.count, .strings = c->strings.data, .string_count = c->strings.count,
        .entry = c->entry};

    const bool *unresolved = program.graph_count ? unresolved_callable_functions(c) : NULL;
    FpasDiagnostic result = fpas_verify_program(&program, unresolved);
    if (result.code != FPAS_OK) {
        const Function *fn = result.function < c->functions.count ? c->functions.data[result.function] : NULL;
        const char *name = fn && fn->name < c->strings.count ? spelling(c, fn->name) : NULL;
        if (name && fn->parallel_node)
            fail(c, fn->pos, "Parallel initializer %s: %s", name, result.message);
        if (result.limit)
            fail(c, fn ? fn->pos : (Position){0}, "%s", result.message);
        if (name)
            fail(c, fn->pos, FPAS_DIAG_INTERNAL ": Invalid IR in %s: %s", name, result.message);
        fail(c, (Position){0}, FPAS_DIAG_INTERNAL ": Invalid IR: %s", result.message);
    }
    return program;
}
