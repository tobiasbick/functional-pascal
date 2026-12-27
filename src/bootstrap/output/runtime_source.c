/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "output/runtime_source.h"
#include "output/runtime_internal.h"
#include "ir/runtime_entries.h"
#include "runtime/exports.h"
#include "platform/entry.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *fpn_source_c_type(FpasTypeId type)
{
    switch (type) {
    case FPAS_TYPE_VOID: return "void";
    case FPAS_TYPE_BOOLEAN: return "bool";
    case FPAS_TYPE_INT8: return "int8_t";
    case FPAS_TYPE_INT16: return "int16_t";
    case FPAS_TYPE_INT32: return "int32_t";
    case FPAS_TYPE_INT64: return "int64_t";
    case FPAS_TYPE_UINT8: return "uint8_t";
    case FPAS_TYPE_UINT16: return "uint16_t";
    case FPAS_TYPE_UINT32: return "uint32_t";
    case FPAS_TYPE_UINT64: return "uint64_t";
    case FPAS_TYPE_ADDRESS: return "uintptr_t";
    default: return NULL;
    }
}

static const char *entry_name(uint32_t entry)
{
    switch (entry) {
    case FPAS_RUNTIME_ENTRY_FOREIGN_FLOAT: return "fpn_foreign_float";
    case FPAS_RUNTIME_ENTRY_BOX_NUMBER: return "fpn_box_number";
    case FPAS_RUNTIME_ENTRY_C_STRING: return "fpn_cstr";
    case FPAS_RUNTIME_ENTRY_C_FLOAT_ARGUMENT: return "fpn_c_float_argument";
    case FPAS_RUNTIME_ENTRY_C_POINTER_ARGUMENT: return "fpn_c_pointer_argument";
    case FPAS_RUNTIME_ENTRY_C_POINTER_RESULT: return "fpn_c_pointer_result";
    default: return NULL;
    }
}

static const struct {
    const char *name;
    const char *signature;
} exports[] = {
#define SOURCE_EXPORT(name, signature) {"fpn_" #name, signature},
    FPN_SOURCE_EXPORTS(SOURCE_EXPORT)
#undef SOURCE_EXPORT
};

static size_t export_index(const FpasProgram *program, const FpasFunction *fn)
{
    FpasString name = program->strings[fn->name];
    for (size_t i = 0; i < sizeof(exports) / sizeof(*exports); ++i) {
        if (name.length == strlen(exports[i].name) &&
            memcmp(name.bytes, exports[i].name, name.length) == 0)
            return i;
    }
    return SIZE_MAX;
}

static const char *native_name(const FpasProgram *program, const FpasFunction *fn)
{
    size_t index = export_index(program, fn);
    return index == SIZE_MAX ? entry_name(fpas_function_entry(fn->flags)) : exports[index].name;
}

static bool never_returns(const Source *source, const FpasFunction *fn)
{
    const char *name = native_name(source->program, fn);
    return name && (strcmp(name, "fpn_raw_fail") == 0 || strcmp(name, "fpn_error") == 0 ||
                    strcmp(name, "fpn_fail_prefix") == 0);
}

static bool validate_exports(const FpasProgram *program)
{
    static const char scalar[] = {
        [FPAS_TYPE_VOID] = 'v', [FPAS_TYPE_ADDRESS] = 'a',
        [FPAS_TYPE_BOOLEAN] = 'b', [FPAS_TYPE_UINT32] = 'd', [FPAS_TYPE_UINT64] = 'u',
        [FPAS_TYPE_UINT8] = 'w', [FPAS_TYPE_INT32] = 'i'
    };
    bool supplied[sizeof(exports) / sizeof(*exports)] = {false};
    for (size_t i = 0; i < program->function_count; ++i) {
        const FpasFunction *fn = &program->functions[i];
        size_t index = export_index(program, fn);
        if (index == SIZE_MAX)
            continue;
        const FpasSignature *sig = &program->types[fn->signature].as.callable;
        const char *expected = exports[index].signature;
        bool matches = !supplied[index] && !fpas_function_entry(fn->flags) &&
                       strlen(expected) == (size_t)sig->parameter_count + 1 &&
                       sig->result_type < sizeof(scalar) && scalar[sig->result_type] == *expected;
        for (uint32_t j = 0; j < sig->parameter_count && matches; ++j) {
            FpasTypeId type = sig->parameter_types[j];
            matches = type < sizeof(scalar) && scalar[type] == expected[j + 1] &&
                      fpas_parameter_mode(sig, j) == FPAS_MODE_VALUE;
        }
        if (!matches) {
            fprintf(stderr, "Invalid or duplicate FPAS runtime export %s\n", exports[index].name);
            return false;
        }
        supplied[index] = true;
    }
    for (size_t i = 0; i < sizeof(exports) / sizeof(*exports); ++i) {
        if (!supplied[i]) {
            fprintf(stderr, "Missing FPAS runtime export %s\n", exports[i].name);
            return false;
        }
    }
    return true;
}

void fpn_source_routine_name(const Source *source, uint32_t index)
{
    const char *name = native_name(source->program, &source->program->functions[index]);
    if (name)
        fputs(name, source->stream);
    else
        fprintf(source->stream, "source_routine_%" PRIu32, index);
}

static bool declaration(const Source *source, uint32_t index, bool no_return)
{
    const FpasFunction *fn = &source->program->functions[index];
    const FpasSignature *sig = &source->program->types[fn->signature].as.callable;
    if (!native_name(source->program, fn))
        fputs("static ", source->stream);
    if (no_return && sig->result_type == FPAS_TYPE_VOID)
        fputs("_Noreturn ", source->stream);
    const char *result = fpn_source_c_type(sig->result_type);
    if (!result)
        return false;
    fprintf(source->stream, "%s ", result);
    fpn_source_routine_name(source, index);
    fputc('(', source->stream);
    if (!sig->parameter_count)
        fputs("void", source->stream);
    for (uint32_t i = 0; i < sig->parameter_count; ++i) {
        const char *parameter = fpn_source_c_type(sig->parameter_types[i]);
        if (!parameter)
            return false;
        fprintf(source->stream, "%s%s p%" PRIu32, i ? ", " : "", parameter, i);
    }
    fputc(')', source->stream);
    return true;
}

static bool symbol_name(FpasString name)
{
    for (size_t i = 0; i < name.length; ++i) {
        char ch = name.bytes[i];
        if (ch != '_' && !(ch >= 'A' && ch <= 'Z') && !(ch >= 'a' && ch <= 'z') &&
            !(i && ch >= '0' && ch <= '9'))
            return false;
    }
    return name.length != 0;
}

static bool declare_externals(const Source *source)
{
    for (size_t i = 0; i < source->program->c_import_count; ++i) {
        const FpasCImport *import = &source->program->c_imports[i];
        FpasString name = source->program->strings[import->symbol];
        const char *result = fpn_source_c_type(source->program->types[import->signature].as.callable.result_type);
        if (!result || !symbol_name(name))
            return false;
        /* Variadic system APIs use the platform's C default promotions. */
        fprintf(source->stream, "extern %s %.*s();\n", result, (int)name.length, name.bytes);
    }
    return true;
}

static bool routine(const Source *source, uint32_t index, const bool *live, const SourceRoutine *routines)
{
    const FpasFunction *fn = &source->program->functions[index];
    bool no_return = !routines[index].returns;
    const FpasSignature *sig = &source->program->types[fn->signature].as.callable;
    FILE *out = source->stream;
    if (!declaration(source, index, no_return))
        return false;
    fputs("\n{\n", out);
    /* Each virtual register has a constant index. Emit scalar locals so the C
     * optimizer can remove copies and avoid materializing a register array. */
    for (uint32_t i = 0; i < fn->register_count; ++i) {
        if (i < sig->parameter_count)
            fprintf(out, "    uint64_t r%u = (uint64_t)p%u;", i, i);
        else
            fprintf(out, "    uint64_t r%u = 0;", i);
        fprintf(out, " (void)r%u;\n", i);
    }
    bool *label = calloc(fn->instruction_count, sizeof(*label));
    if (!label)
        return false;
    const FpasInstruction *code = source->program->instructions + fn->first_instruction;
    for (uint32_t i = 0; i < fn->instruction_count; ++i) {
        if (!live[i])
            continue;
        if (code[i].opcode == FPAS_OP_JUMP)
            label[code[i].a] = true;
        if (code[i].opcode == FPAS_OP_BRANCH)
            label[code[i].b] = label[code[i].c] = true;
        if (code[i].opcode == FPAS_OP_RUNTIME_STACK)
            fprintf(out, "    uint64_t stack_%u[%u];\n", i, code[i].b / 8);
        if (code[i].opcode == FPAS_OP_RUNTIME_IMAGE && code[i].b == FPAS_IMAGE_STORAGE)
            fprintf(out, "    static uint64_t storage_%u[%u];\n", i, code[i].c / 8);
    }
    bool ok = true;
    for (uint32_t i = 0; i < fn->instruction_count && ok; ++i) {
        if (!live[i])
            continue;
        if (label[i])
            fprintf(out, "at_%u:\n", i);
        ok = fpn_source_instruction(source, fn, code[i], i, no_return);
        /* Preserve the C result type for callbacks. MSVC only accepts _Noreturn on void routines. */
        if (ok && code[i].opcode == FPAS_OP_CALL && code[i].a != FPAS_NONE &&
            !fpas_function_entry(source->program->functions[code[i].b].flags) && !routines[code[i].b].returns)
            fputs("    SOURCE_UNREACHABLE();\n", out);
    }
    free(label);
    fputs("}\n\n", out);
    return ok;
}

static bool emit_source(const Source *source, const SourceRoutine *routines, const bool *live)
{
    const FpasProgram *program = source->program;
    FILE *out = source->stream;
    fputs("#include \"runtime/bindings.h\"\n#include \"runtime/runtime.h\"\n"
          "#include \"runtime/source_ops.h\"\n#include \"runtime/source_atomics.h\"\n\n", out);
    fputs("#include \"runtime/layout.h\"\n\n"
          "static uint64_t fpn_execution_cells[FPN_TASK_STATE_SIZE / FPN_WORD_SIZE];\n\n", out);
    if (!declare_externals(source))
        return false;
    fputc('\n', out);
    for (uint32_t i = 0; i < program->function_count; ++i)
        if (routines[i].required) {
            if (!declaration(source, i, !routines[i].returns))
                return false;
            fputs(";\n", out);
        }
    for (uint32_t i = 0; i < program->function_count; ++i)
        if (routines[i].required && !routine(source, i, live + program->functions[i].first_instruction, routines))
            return false;
    fputs("FpnRuntimeBinding fpn_runtime_bindings[FPAS_RUNTIME_ENTRY_MAX + 1] = {\n", out);
    for (uint32_t i = 0; i < program->function_count; ++i) {
        uint32_t entry = fpas_function_entry(program->functions[i].flags);
        if (entry >= FPAS_RUNTIME_ENTRY_OWNER_ATTACH) {
            fprintf(out, "    [%u] = {.address = (uintptr_t)", entry);
            fpn_source_routine_name(source, i);
            fputs("},\n", out);
        }
    }
    fputs("};\n", out);
    return !ferror(out);
}

static bool generate(const Source *source)
{
    const FpasProgram *program = source->program;
    for (size_t i = 0; i < program->function_count; ++i)
        if (i != program->entry && !(program->functions[i].flags & FPAS_FUNCTION_RUNTIME))
            return false;
    SourceRoutine *routines = calloc(program->function_count, sizeof(*routines));
    bool *live = calloc(program->instruction_count, sizeof(*live));
    bool ok = false;
    if (routines && live) {
        for (size_t i = 0; i < program->function_count; ++i) {
            const FpasFunction *fn = &program->functions[i];
            routines[i].required = i != program->entry &&
                (native_name(program, fn) || fpas_function_entry(fn->flags) >= FPAS_RUNTIME_ENTRY_OWNER_ATTACH);
            routines[i].terminal = never_returns(source, fn);
        }
        ok = fpn_source_reachability(program, routines, live) && emit_source(source, routines, live);
    }
    free(live);
    free(routines);
    return ok;
}

bool write_runtime_source(const FpasProgram *program, const char *output)
{
    const FpasFunction *entry = &program->functions[program->entry];
    if (program->global_count || program->graph_count || entry->instruction_count != 1 ||
        program->instructions[entry->first_instruction].opcode != FPAS_OP_RETURN_VOID) {
        fputs("The FPAS runtime requires an empty program body and no managed globals\n", stderr);
        return false;
    }
    bool supplied[FPAS_RUNTIME_ENTRY_MAX + 1] = {false};
    for (size_t i = 0; i < program->function_count; ++i)
        supplied[fpas_function_entry(program->functions[i].flags)] = true;
    for (uint32_t i = FPAS_RUNTIME_ENTRY_OWNER_ATTACH; i <= FPAS_RUNTIME_ENTRY_MAX; ++i) {
        if (!supplied[i]) {
            fprintf(stderr, "The FPAS runtime is missing entry %u\n", i);
            return false;
        }
    }
    if (!validate_exports(program))
        return false;
    FILE *stream = fpas_bootstrap_open(output, "wb");
    if (!stream) {
        perror(output);
        return false;
    }
    bool ok = generate(&(Source){stream, program});
    if (fclose(stream) != 0)
        ok = false;
    if (!ok) {
        fprintf(stderr, "Cannot write FPAS runtime source: %s\n", output);
        (void)fpas_bootstrap_remove(output);
    }
    return ok;
}
