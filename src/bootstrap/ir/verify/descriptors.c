/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/layout/types.h"
#include "numeric/number.h"
#include "text/utf8.h"

#include <string.h>

static FpasDiagnostic invalid(size_t function, size_t instruction, const char *message)
{
    return (FpasDiagnostic){FPAS_INVALID_PROGRAM, function, instruction, message, NULL};
}

static FpasDiagnostic verify_source_metadata(const FpasProgram *program)
{
    for (size_t index = 0; index < program->trace_count; ++index) {
        FpasTracePoint point = program->trace[index];
        if (point.function >= program->function_count ||
            point.instruction >= program->functions[point.function].instruction_count ||
            point.path >= program->string_count || !program->strings[point.path].usable_name || point.line == 0) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid native trace point");
        }
        if (index != 0) {
            FpasTracePoint previous = program->trace[index - 1];
            if (previous.function > point.function ||
                (previous.function == point.function && previous.instruction >= point.instruction)) {
                return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Native trace points must be ordered and unique");
            }
        }
    }
    for (size_t index = 0; index < program->debug_binding_count; ++index) {
        FpasDebugBinding binding = program->debug_bindings[index];
        if (binding.function >= program->function_count || binding.name >= program->string_count ||
            !program->strings[binding.name].usable_name ||
            (index != 0 && program->debug_bindings[index - 1].function > binding.function)) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid debugger binding");
        }
        const FpasFunction *function = &program->functions[binding.function];
        if (binding.slot >= function->register_count || binding.first >= binding.past ||
            binding.past > function->instruction_count) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid debugger binding range");
        }
    }
    return (FpasDiagnostic){.function = FPAS_NO_INDEX, .instruction = FPAS_NO_INSTRUCTION};
}

FpasDiagnostic fpas_verify_descriptors(const FpasProgram *program)
{
    if (program == NULL || program->instructions == NULL || program->instruction_count == 0 ||
        program->functions == NULL || program->entry >= program->function_count ||
        program->types == NULL || program->type_count == 0 ||
        (program->constant_count != 0 && program->constants == NULL) ||
        (program->global_count != 0 && program->globals == NULL) ||
        (program->import_count != 0 && program->imports == NULL) ||
        (program->c_library_count != 0 && program->c_libraries == NULL) ||
        (program->c_import_count != 0 && program->c_imports == NULL) ||
        (program->graph_count != 0 && program->graphs == NULL) ||
        (program->string_count != 0 && program->strings == NULL) ||
        (program->trace_count != 0 && program->trace == NULL) ||
        (program->debug_binding_count != 0 && program->debug_bindings == NULL)) {
        return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid in-memory program descriptor");
    }
    if (program->instruction_count > FPAS_MAX_IMAGE_SIZE / sizeof(FpasInstruction) ||
        program->constant_count > FPAS_METADATA_LIMIT / sizeof(*program->constants) ||
        program->type_count > FPAS_METADATA_LIMIT / sizeof(*program->types) ||
        program->global_count > FPAS_METADATA_LIMIT / sizeof(*program->globals) ||
        program->import_count > FPAS_METADATA_LIMIT / sizeof(*program->imports) ||
        program->c_library_count > FPAS_METADATA_LIMIT / sizeof(*program->c_libraries) ||
        program->c_import_count > FPAS_METADATA_LIMIT / sizeof(*program->c_imports) ||
        program->graph_count > FPAS_METADATA_LIMIT / sizeof(*program->graphs) ||
        program->string_count > FPAS_METADATA_LIMIT / sizeof(*program->strings) ||
        program->trace_count > FPAS_MAX_IMAGE_SIZE / FPAS_WIRE_TRACE_SIZE ||
        program->debug_binding_count > FPAS_MAX_IMAGE_SIZE / FPAS_WIRE_DEBUG_SIZE ||
        program->function_count > program->instruction_count) {
        return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Program descriptor exceeds compiler IR limits");
    }

    size_t string_bytes = FPAS_MAX_IMAGE_SIZE;
    for (size_t index = 0; index < program->string_count; ++index) {
        FpasString string = program->strings[index];
        if (string.length > string_bytes || (string.length != 0 && string.bytes == NULL) ||
            !fpas_valid_utf8((const uint8_t *)string.bytes, string.length) ||
            (string.usable_name && (string.length == 0 || memchr(string.bytes, '\0', string.length) != NULL))) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid string table entry");
        }
        string_bytes -= string.length;
    }
    size_t file_entries = FPAS_MAX_IMAGE_SIZE / sizeof(FpasCFile);
    for (size_t index = 0; index < program->c_library_count; ++index) {
        FpasCLibrary library = program->c_libraries[index];
        if (library.file_count == 0 || library.files == NULL || library.file_count > file_entries) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid C library file table");
        }
        file_entries -= library.file_count;
    }

    for (size_t index = 0; index < program->constant_count; ++index) {
        FpasConstant constant = program->constants[index];
        const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count, constant.type);
        FpasTypeId storage = fpas_storage_type(constant.type, type);
        bool canonical;
        if (storage == FPAS_TYPE_BOOLEAN) {
            canonical = constant.value.high == 0 && constant.value.low <= 1;
        } else if (storage == FPAS_TYPE_STRING) {
            canonical = program->strings != NULL && constant.value.high == 0 &&
                        constant.value.low < program->string_count;
        } else if (storage == FPAS_TYPE_ADDRESS) {
            canonical = constant.value.high == 0;
        } else if (storage == FPAS_TYPE_CHAR) {
            canonical = constant.value.high == 0 && fpas_valid_scalar(constant.value.low);
        } else {
            canonical = fpas_is_number(storage) && fpas_number_bits_valid((uint8_t)storage, constant.value) &&
                        fpas_value_within_bounds(type, constant.value);
        }
        if (!canonical) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid scalar constant");
        }
    }
    size_t field_budget = FPAS_MAX_IMAGE_SIZE / 8;
    size_t variant_budget = FPAS_MAX_IMAGE_SIZE / 20;
    size_t parameter_budget = FPAS_MAX_IMAGE_SIZE / 8;
    for (size_t index = 0; index < program->type_count; ++index) {
        const FpasTypeDescriptor *type = &program->types[index];
        if (type->kind != FPAS_TYPE_KIND_CALLABLE) {
            const char *error = fpas_verify_value_descriptor(program, type, &field_budget, &variant_budget);
            if (error != NULL) {
                return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, error);
            }
            continue;
        }
        const FpasSignature *signature = &type->as.callable;
        if ((signature->result_type != FPAS_TYPE_VOID &&
             !fpas_verify_value_type(program, signature->result_type)) ||
            (signature->parameter_count != 0 && signature->parameter_types == NULL) ||
            signature->parameter_count > FPAS_MAX_IMAGE_SIZE / sizeof(FpasBits) ||
            signature->parameter_count > parameter_budget) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid function signature");
        }
        parameter_budget -= signature->parameter_count;
        for (uint32_t parameter = 0; parameter < signature->parameter_count; ++parameter) {
            uint8_t mode = fpas_parameter_mode(signature, parameter);
            FpasTypeId id = signature->parameter_types[parameter];
            if (mode > FPAS_MODE_HOST_OWNER ||
                !fpas_verify_value_type(program, id)) {
                return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid parameter type");
            }
        }
    }

    size_t first = 0;
    size_t register_budget = FPAS_MAX_IMAGE_SIZE / 8;
    for (size_t index = 0; index < program->function_count; ++index) {
        const FpasFunction *function = &program->functions[index];
        if (function->name >= program->string_count || !program->strings[function->name].usable_name) {
            return invalid(index, FPAS_NO_INSTRUCTION, "Invalid function name");
        }
        if (function->signature >= program->type_count ||
            program->types[function->signature].kind != FPAS_TYPE_KIND_CALLABLE || function->first_instruction != first ||
            function->instruction_count == 0 || function->instruction_count > program->instruction_count - first ||
            (function->register_count != 0 && function->register_types == NULL) ||
            function->register_count > FPAS_MAX_IMAGE_SIZE / sizeof(FpasBits) ||
            function->register_count > register_budget) {
            return invalid(index, FPAS_NO_INSTRUCTION, "Invalid function descriptor");
        }
        register_budget -= function->register_count;
        const FpasSignature *signature = &program->types[function->signature].as.callable;
        uint32_t captures = function->capture_count;
        if (captures > function->register_count || signature->parameter_count > function->register_count - captures ||
            (index == program->entry &&
             (captures != 0 || signature->parameter_count != 0))) {
            return invalid(index, FPAS_NO_INSTRUCTION, "Invalid function capture or parameter count");
        }
        for (uint32_t reg = 0; reg < function->register_count; ++reg) {
            FpasTypeId type = function->register_types[reg];
            FpasRegisterRole role = fpas_register_role(function, reg);
            if (!fpas_verify_value_type(program, type) || role > FPAS_ROLE_BORROW ||
                (reg < captures && role != FPAS_ROLE_VALUE)) {
                return invalid(index, FPAS_NO_INSTRUCTION, "Invalid register type or role");
            }
            if (reg >= captures && reg - captures < signature->parameter_count &&
                (type != signature->parameter_types[reg - captures] ||
                 fpas_parameter_mode(signature, reg - captures) == FPAS_MODE_HOST_OWNER ||
                 role != (fpas_parameter_mode(signature, reg - captures) != FPAS_MODE_VALUE ?
                          FPAS_ROLE_BORROW : FPAS_ROLE_VALUE))) {
                return invalid(index, FPAS_NO_INSTRUCTION, "Register type does not match the function signature");
            }
        }
        first += function->instruction_count;
    }
    if (first != program->instruction_count) {
        return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Functions must cover the instruction section");
    }
    for (size_t index = 0; index < program->type_count; ++index) {
        const FpasTypeDescriptor *type = &program->types[index];
        if (!fpas_owned_record(type)) {
            continue;
        }
        uint32_t release = type->as.record.release_index - 1;
        if (release >= program->function_count || !fpas_release_target(program, release)) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid record release function");
        }
        const FpasFunction *function = &program->functions[release];
        const FpasSignature *signature = &program->types[function->signature].as.callable;
        if ((function->flags & FPAS_FUNCTION_RUNTIME) != 0) {
            return invalid(release, FPAS_NO_INSTRUCTION, "A record release function cannot be a runtime routine");
        }
        if (function->capture_count != 0 || signature->result_type != FPAS_TYPE_VOID ||
            signature->parameter_types[0] != index + FPAS_FIRST_DESCRIPTOR) {
            return invalid(release, FPAS_NO_INSTRUCTION, "Record release signature does not match Self");
        }
    }
    for (size_t index = 0; index < program->global_count; ++index) {
        FpasGlobal global = program->globals[index];
        if (!fpas_verify_value_type(program, global.type) || global.initializer >= program->function_count) {
            return invalid(FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, "Invalid global type or initializer function");
        }
        const FpasFunction *initializer = &program->functions[global.initializer];
        const FpasSignature *signature = &program->types[initializer->signature].as.callable;
        if ((initializer->flags & FPAS_FUNCTION_RUNTIME) != 0) {
            return invalid(global.initializer, FPAS_NO_INSTRUCTION, "A global initializer cannot be a runtime routine");
        }
        if (initializer->capture_count != 0 || signature->parameter_count != 0 || signature->result_type != global.type) {
            return invalid(global.initializer, FPAS_NO_INSTRUCTION, "Initializer does not match the global type");
        }
    }
    return verify_source_metadata(program);
}
