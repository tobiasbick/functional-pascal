/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/instructions/links.h"
#include "host/catalog.h"
#include "verify/layout/types.h"

/* Report whether a C signature uses a Boolean or an address, which only runtime routines pass. */
static bool raw_only(const FpasSignature *signature)
{
    if (signature->result_type == FPAS_TYPE_BOOLEAN || signature->result_type == FPAS_TYPE_ADDRESS) {
        return true;
    }
    for (uint32_t index = 0; index < signature->parameter_count; ++index) {
        FpasTypeId type = signature->parameter_types[index];
        if (type == FPAS_TYPE_BOOLEAN || type == FPAS_TYPE_ADDRESS) {
            return true;
        }
    }
    return false;
}

static bool match_window(const FpasFunction *function, uint32_t base, uint32_t count,
                         const FpasTypeId *expected, uint32_t expected_count, const FpasSignature *signature)
{
    if (count != expected_count || (count == 0 && base != 0) ||
        base > function->register_count || count > function->register_count - base) {
        return false;
    }
    for (uint32_t slot = 0; slot < count; ++slot) {
        FpasRegisterRole role = signature != NULL && fpas_parameter_mode(signature, slot) != FPAS_MODE_VALUE ?
                                  FPAS_ROLE_BORROW : FPAS_ROLE_VALUE;
        if (function->register_types[base + slot] != expected[slot] ||
            fpas_register_role(function, base + slot) != role) {
            return false;
        }
    }
    return true;
}

static const char *verify_call(const FpasProgram *program, const FpasFunction *function,
                               FpasInstruction instruction, const uint8_t *layouts)
{
    const FpasTypeDescriptor *type;
    if (instruction.opcode == FPAS_OP_HOST_CALL) {
        FpasHostOperation operation = fpas_host_import_operation(program, instruction.b);
        if (operation == FPAS_HOST_UNKNOWN || fpas_host_release(operation)) {
            return "HOST_CALL requires a valid import other than the reserved release operation";
        }
        type = &program->types[program->imports[instruction.b].signature];
    } else if (instruction.opcode == FPAS_OP_CALL_C) {
        if (instruction.b >= program->c_import_count) {
            return "CALL_C requires a valid C import";
        }
        type = &program->types[program->c_imports[instruction.b].signature];
        if ((function->flags & FPAS_FUNCTION_RUNTIME) == 0 && raw_only(&type->as.callable)) {
            return "Only a runtime routine passes Booleans and addresses to C";
        }
    } else if (instruction.opcode == FPAS_OP_CALL_VALUE) {
        if (instruction.b >= function->register_count) {
            return "CALL_VALUE callable register is out of range";
        }
        FpasTypeId id = function->register_types[instruction.b];
        type = fpas_type_descriptor(program->types, program->type_count, id);
        if (!fpas_callable_type(type) || fpas_register_role(function, instruction.b) != FPAS_ROLE_VALUE) {
            return "CALL_VALUE requires a callable register";
        }
    } else {
        if (instruction.b >= program->function_count) {
            return "CALL target function is out of range";
        }
        const FpasFunction *callee = &program->functions[instruction.b];
        if (fpas_release_target(program, instruction.b)) {
            return "Only cleanup can call a record release function";
        }
        if (callee->capture_count != 0) {
            return "CALL requires a capture-free function";
        }
        type = &program->types[callee->signature];
    }

    const FpasSignature *signature = &type->as.callable;
    if (!match_window(function, instruction.c, instruction.d, signature->parameter_types, signature->parameter_count, signature)) {
        return "Call argument window or types do not match the callee";
    }
    if (signature->result_type == FPAS_TYPE_VOID) {
        return instruction.a == FPAS_NONE ? NULL : "A procedure call requires the none destination";
    }
    FpasRegisterRole role = fpas_layout_owns(layouts, signature->result_type) ?
                              FPAS_ROLE_OWNER : FPAS_ROLE_VALUE;
    return instruction.a < function->register_count &&
           fpas_register_role(function, instruction.a) == role &&
           function->register_types[instruction.a] == signature->result_type ?
           NULL : "Call result register does not match the callee";
}

const char *fpas_verify_link(const FpasProgram *program, const FpasFunction *function,
                               FpasInstruction instruction, const uint8_t *layouts)
{
    const FpasTypeId *registers = function->register_types;
    switch (instruction.opcode) {
    case FPAS_OP_CALL:
    case FPAS_OP_CALL_VALUE:
    case FPAS_OP_HOST_CALL:
    case FPAS_OP_CALL_C:
        return verify_call(program, function, instruction, layouts);
    case FPAS_OP_MAKE_CLOSURE: {
        if (instruction.b >= program->function_count) {
            return "MAKE_CLOSURE target function is out of range";
        }
        if (fpas_release_target(program, instruction.b)) {
            return "A record release function cannot be captured";
        }
        const FpasFunction *callee = &program->functions[instruction.b];
        if ((callee->flags & FPAS_FUNCTION_RUNTIME) != 0) {
            return "A runtime routine cannot be captured";
        }
        if (registers[instruction.a] != callee->signature + FPAS_FIRST_DESCRIPTOR) {
            return "MAKE_CLOSURE result does not match the function's signature ID";
        }
        return match_window(function, instruction.c, instruction.d, callee->register_types, callee->capture_count, NULL) ?
               NULL : "MAKE_CLOSURE capture window or types do not match the function";
    }
    case FPAS_OP_GLOBAL_GET:
        return instruction.b < program->global_count && registers[instruction.a] == program->globals[instruction.b].type ?
               NULL : "GLOBAL_GET index or register type does not match a global";
    case FPAS_OP_GLOBAL_SET:
        return instruction.a < program->global_count && program->globals[instruction.a].mutable &&
               registers[instruction.b] == program->globals[instruction.a].type ?
               NULL : "GLOBAL_SET requires a mutable global with the value's type";
    default:
        return "Unknown call, closure or global instruction";
    }
}
