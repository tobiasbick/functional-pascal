/* [Documentation](../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/verify.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    FpasProgram program;
    FpasFunction functions[2];
    FpasTracePoint trace[2];
    FpasDebugBinding bindings[2];
    FpasString strings[4];
} Fixture;

static void initialize(Fixture *fixture)
{
    static const FpasTypeId registers[] = {FPAS_TYPE_INT64};
    static const FpasInstruction instructions[] = {
        {.opcode = FPAS_OP_RETURN_VOID}, {.opcode = FPAS_OP_RETURN_VOID}
    };
    static const FpasTypeDescriptor types[] = {
        {.kind = FPAS_TYPE_KIND_CALLABLE, .as.callable = {.result_type = FPAS_TYPE_VOID}}
    };
    *fixture = (Fixture){0};
    fixture->strings[0] = (FpasString){.bytes = "main", .length = 4, .usable_name = true};
    fixture->strings[1] = (FpasString){.bytes = "source.fpas", .length = 11, .usable_name = true};
    fixture->strings[2] = (FpasString){.bytes = "value", .length = 5, .usable_name = true};
    fixture->strings[3] = (FpasString){.bytes = "", .length = 0};
    for (uint32_t index = 0; index < 2; ++index) {
        fixture->functions[index] = (FpasFunction){
            .name = 0, .signature = 0, .first_instruction = index, .instruction_count = 1,
            .register_count = 1, .register_types = registers
        };
        fixture->trace[index] = (FpasTracePoint){.function = index, .path = 1, .line = index + 1};
        fixture->bindings[index] = (FpasDebugBinding){.function = index, .past = 1, .name = 2};
    }
    fixture->program = (FpasProgram){
        .instructions = instructions, .instruction_count = 2, .types = types, .type_count = 1,
        .functions = fixture->functions, .function_count = 2,
        .strings = fixture->strings, .string_count = 4,
        .trace = fixture->trace, .trace_count = 2,
        .debug_bindings = fixture->bindings, .debug_binding_count = 2, .debug = true
    };
}

static bool expect(const Fixture *fixture, const char *message)
{
    FpasDiagnostic diagnostic = fpas_verify_program(&fixture->program, NULL);
    if (message == NULL) {
        if (diagnostic.code == FPAS_OK)
            return true;
        fprintf(stderr, "Expected valid metadata, got %s\n", diagnostic.message);
        return false;
    }
    if (diagnostic.code == FPAS_INVALID_PROGRAM && diagnostic.message != NULL &&
        strcmp(diagnostic.message, message) == 0)
        return true;
    fprintf(stderr, "Expected %s, got %s\n", message,
            diagnostic.message == NULL ? "success" : diagnostic.message);
    return false;
}

static bool names(void)
{
    Fixture fixture;
    initialize(&fixture);
    fixture.functions[0].name = 4;
    if (!expect(&fixture, "Invalid function name"))
        return false;
    fixture.functions[0].name = 3;
    if (!expect(&fixture, "Invalid function name"))
        return false;
    fixture.functions[0].name = 0;
    return expect(&fixture, NULL);
}

static bool tables(void)
{
    Fixture fixture;
    initialize(&fixture);
    fixture.program.trace = NULL;
    if (!expect(&fixture, "Invalid in-memory program descriptor"))
        return false;
    fixture.program.trace_count = 0;
    if (!expect(&fixture, NULL))
        return false;
    fixture.program.debug_bindings = NULL;
    if (!expect(&fixture, "Invalid in-memory program descriptor"))
        return false;
    fixture.program.debug_binding_count = 0;
    if (!expect(&fixture, NULL))
        return false;

    initialize(&fixture);
    fixture.program.trace_count = FPAS_MAX_IMAGE_SIZE / FPAS_WIRE_TRACE_SIZE + 1;
    if (!expect(&fixture, "Program descriptor exceeds compiler IR limits"))
        return false;
    initialize(&fixture);
    fixture.program.debug_binding_count = FPAS_MAX_IMAGE_SIZE / FPAS_WIRE_DEBUG_SIZE + 1;
    return expect(&fixture, "Program descriptor exceeds compiler IR limits");
}

static bool trace_points(void)
{
    Fixture fixture;
    initialize(&fixture);
    const FpasTracePoint valid = fixture.trace[1];
    fixture.trace[1].function = 2;
    if (!expect(&fixture, "Invalid native trace point"))
        return false;
    fixture.trace[1] = valid;
    fixture.trace[1].instruction = 1;
    if (!expect(&fixture, "Invalid native trace point"))
        return false;
    fixture.trace[1] = valid;
    fixture.trace[1].path = 4;
    if (!expect(&fixture, "Invalid native trace point"))
        return false;
    fixture.trace[1].path = 3;
    if (!expect(&fixture, "Invalid native trace point"))
        return false;
    fixture.trace[1] = valid;
    fixture.trace[1].line = 0;
    if (!expect(&fixture, "Invalid native trace point"))
        return false;
    fixture.trace[1] = fixture.trace[0];
    if (!expect(&fixture, "Native trace points must be ordered and unique"))
        return false;
    fixture.trace[0] = valid;
    return expect(&fixture, "Native trace points must be ordered and unique");
}

static bool debug_bindings(void)
{
    Fixture fixture;
    initialize(&fixture);
    const FpasDebugBinding valid = fixture.bindings[1];
    fixture.bindings[1].function = 2;
    if (!expect(&fixture, "Invalid debugger binding"))
        return false;
    fixture.bindings[1] = valid;
    fixture.bindings[1].name = 4;
    if (!expect(&fixture, "Invalid debugger binding"))
        return false;
    fixture.bindings[1].name = 3;
    if (!expect(&fixture, "Invalid debugger binding"))
        return false;
    fixture.bindings[1] = valid;
    fixture.bindings[1].slot = 1;
    if (!expect(&fixture, "Invalid debugger binding range"))
        return false;
    fixture.bindings[1] = valid;
    fixture.bindings[1].first = 1;
    if (!expect(&fixture, "Invalid debugger binding range"))
        return false;
    fixture.bindings[1] = valid;
    fixture.bindings[1].past = 2;
    if (!expect(&fixture, "Invalid debugger binding range"))
        return false;
    fixture.bindings[1] = fixture.bindings[0];
    fixture.bindings[0] = valid;
    return expect(&fixture, "Invalid debugger binding");
}

static bool runtime_hook_calls(void)
{
    Fixture fixture;
    initialize(&fixture);
    static const FpasTypeId address[] = {FPAS_TYPE_ADDRESS};
    static const FpasTypeDescriptor types[] = {
        {.kind = FPAS_TYPE_KIND_CALLABLE, .as.callable = {.result_type = FPAS_TYPE_VOID}},
        {.kind = FPAS_TYPE_KIND_CALLABLE, .as.callable = {
            .result_type = FPAS_TYPE_VOID, .parameter_count = 1, .parameter_types = address}}
    };
    const uint32_t runtime = FPAS_FUNCTION_RUNTIME;
    const FpasFunction functions[] = {
        {.instruction_count = 1},
        {.signature = 1, .first_instruction = 1, .instruction_count = 2,
         .register_count = 1, .register_types = address,
         .flags = runtime | (FPAS_RUNTIME_ENTRY_RAW_FREE << FPAS_RUNTIME_ENTRY_SHIFT)},
        {.signature = 1, .first_instruction = 3, .instruction_count = 2,
         .register_count = 1, .register_types = address, .flags = runtime}
    };
    FpasInstruction instructions[] = {
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_CALL, .a = FPAS_NONE, .b = 2, .d = 1},
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_COPY},
        {.opcode = FPAS_OP_RETURN_VOID}
    };
    fixture.program.functions = functions;
    fixture.program.function_count = sizeof(functions) / sizeof(*functions);
    fixture.program.instructions = instructions;
    fixture.program.instruction_count = sizeof(instructions) / sizeof(*instructions);
    fixture.program.types = types;
    fixture.program.type_count = sizeof(types) / sizeof(*types);
    fixture.program.trace_count = 0;
    fixture.program.debug_binding_count = 0;
    if (!expect(&fixture, NULL))
        return false;
    instructions[3].opcode = FPAS_OP_FREE;
    return expect(&fixture, "A runtime entry cannot call itself");
}

/* A raw CAS reads all four registers. Store and fence have no destination. */
static bool atomic_windows(void)
{
    Fixture fixture;
    initialize(&fixture);
    FpasTypeId registers[] = {
        FPAS_TYPE_ADDRESS, FPAS_TYPE_UINT64, FPAS_TYPE_INT32, FPAS_TYPE_INT32, FPAS_TYPE_INT32
    };
    FpasTypeDescriptor types[] = {
        fixture.program.types[0],
        {.kind = FPAS_TYPE_KIND_CALLABLE, .as.callable = {.parameter_count = 4, .parameter_types = registers}}
    };
    FpasInstruction steps[] = {
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_ATOMIC, .a = 4, .c = 4, .d = FPAS_ATOMIC_COMPARE_EXCHANGE},
        {.opcode = FPAS_OP_ATOMIC, .a = FPAS_NONE, .c = 3, .d = FPAS_ATOMIC_STORE},
        {.opcode = FPAS_OP_ATOMIC, .a = FPAS_NONE, .d = FPAS_ATOMIC_FENCE},
        {.opcode = FPAS_OP_RETURN_VOID}
    };
    fixture.functions[1] = (FpasFunction){.signature = 1, .first_instruction = 1, .instruction_count = 4,
                                         .register_count = 5, .register_types = registers};
    fixture.program.types = types;
    fixture.program.type_count = 2;
    fixture.program.instructions = steps;
    fixture.program.instruction_count = sizeof(steps) / sizeof(*steps);
    if (!expect(&fixture, NULL))
        return false;
    types[1].as.callable.parameter_count = 3;
    if (!expect(&fixture, "Instruction reads an uninitialized register"))
        return false;
    types[1].as.callable.parameter_count = 4;
    registers[3] = FPAS_TYPE_UINT32;
    if (!expect(&fixture, "Invalid ATOMIC argument type or role"))
        return false;
    registers[3] = FPAS_TYPE_INT32;
    steps[1].b = UINT32_MAX;
    if (!expect(&fixture, "Invalid ATOMIC argument window"))
        return false;
    steps[1].b = 0;
    steps[1].a = FPAS_NONE;
    if (!expect(&fixture, "Invalid ATOMIC destination"))
        return false;
    steps[1].a = 4;
    steps[2].a = 4;
    if (!expect(&fixture, "Invalid ATOMIC destination"))
        return false;
    steps[2].a = FPAS_NONE;
    steps[3].c = 1;
    if (!expect(&fixture, "Fence and pause take no operands"))
        return false;
    steps[3].d = UINT32_MAX;
    return expect(&fixture, "Invalid ATOMIC operation");
}

static bool recursive_types(void)
{
    Fixture fixture;
    initialize(&fixture);
    FpasField record_field = {.name = 2, .type = FPAS_FIRST_DESCRIPTOR + 2};
    FpasField payload_field = {.name = 2, .type = FPAS_FIRST_DESCRIPTOR + 1};
    FpasVariant variants[] = {
        {.name = 2, .field_count = 1, .fields = &payload_field},
        {.name = 0}
    };
    FpasTypeDescriptor types[] = {
        fixture.program.types[0],
        {.kind = FPAS_TYPE_KIND_RECORD,
         .as.record = {.name = 2, .field_count = 1, .fields = &record_field}},
        {.kind = FPAS_TYPE_KIND_ENUM,
         .as.sum = {.name = 0, .count = 2, .flavor = 1, .variants = variants}}
    };
    fixture.program.types = types;
    fixture.program.type_count = sizeof(types) / sizeof(*types);
    if (!expect(&fixture, NULL))
        return false;
    variants[1].name = 4;
    if (!expect(&fixture, "Invalid enum variant name"))
        return false;
    variants[1].name = 3;
    if (!expect(&fixture, "Invalid enum variant name"))
        return false;
    variants[1].name = 0;
    types[2].as.sum.count = 1;
    return expect(&fixture, "A recursive type has no finite value");
}

static bool forward_layouts(void)
{
    Fixture fixture;
    initialize(&fixture);
    enum { last = 8192 };
    static FpasTypeDescriptor types[last + 1];
    static FpasField fields[last][2];
    types[0] = fixture.program.types[0];
    for (uint32_t id = 1; id < last; ++id) {
        fields[id][0] = (FpasField){.name = 0, .type = FPAS_FIRST_DESCRIPTOR + id + 1};
        fields[id][1] = (FpasField){.name = 2, .type = FPAS_FIRST_DESCRIPTOR + id + 1};
        types[id] = (FpasTypeDescriptor){.kind = FPAS_TYPE_KIND_RECORD,
            .as.record = {.name = 2, .field_count = 2, .fields = fields[id]}};
    }
    fixture.program.types = types;
    fixture.program.type_count = last + 1;
    types[last] = (FpasTypeDescriptor){.kind = FPAS_TYPE_KIND_RESULT,
        .as.pair = {FPAS_FIRST_DESCRIPTOR + 1, FPAS_TYPE_INT64}};
    if (!expect(&fixture, NULL))
        return false;
    types[last].as.pair.second = FPAS_FIRST_DESCRIPTOR + last;
    if (!expect(&fixture, "A recursive type has no finite value"))
        return false;
    types[last] = (FpasTypeDescriptor){.kind = FPAS_TYPE_KIND_ARRAY, .as.element = FPAS_FIRST_DESCRIPTOR + 1};
    return expect(&fixture, NULL);
}

static bool repeated_borrows(void)
{
    Fixture fixture;
    initialize(&fixture);
    static const FpasTypeId types[] = {
        FPAS_TYPE_INT64, FPAS_TYPE_INT64, FPAS_TYPE_INT64, FPAS_TYPE_INT64
    };
    static const uint8_t roles[] = {FPAS_ROLE_VALUE, FPAS_ROLE_PLACE, FPAS_ROLE_BORROW, FPAS_ROLE_BORROW};
    static const FpasConstant zero = {.type = FPAS_TYPE_INT64};
    /* A full backward scan per borrow would exhaust the verification budget. */
    enum { repetitions = 12000 };
    static FpasInstruction steps[2 * repetitions + 4];
    steps[0] = (FpasInstruction){.opcode = FPAS_OP_LOAD_CONST};
    steps[1] = (FpasInstruction){.opcode = FPAS_OP_LOCAL_PLACE, .a = 1};
    uint32_t pc = 2;
    for (uint32_t i = 0; i < repetitions; ++i) {
        steps[pc++] = (FpasInstruction){.opcode = FPAS_OP_BORROW, .a = 2, .b = 1, .c = FPAS_MODE_VAR};
        steps[pc++] = (FpasInstruction){.opcode = FPAS_OP_END_BORROW, .a = 2};
    }
    steps[pc++] = (FpasInstruction){.opcode = FPAS_OP_RETURN_VOID};
    steps[pc] = (FpasInstruction){.opcode = FPAS_OP_RETURN_VOID};
    fixture.functions[0].register_count = 4;
    fixture.functions[0].register_types = types;
    fixture.functions[0].register_roles = roles;
    fixture.functions[0].instruction_count = pc;
    fixture.functions[1].first_instruction = pc;
    fixture.program.constants = &zero;
    fixture.program.constant_count = 1;
    fixture.program.instructions = steps;
    fixture.program.instruction_count = pc + 1;
    if (!expect(&fixture, NULL))
        return false;
    steps[pc - 2] = (FpasInstruction){.opcode = FPAS_OP_BORROW, .a = 3, .b = 1, .c = FPAS_MODE_VAR};
    return expect(&fixture, "Statically overlapping exclusive borrows");
}

static bool forwarded_borrows(void)
{
    Fixture fixture;
    initialize(&fixture);
    enum { pair = FPAS_FIRST_DESCRIPTOR + 1 };
    const uint8_t modes[] = {FPAS_MODE_VAR, FPAS_MODE_VAR};
    const FpasTypeId registers[] = {pair, pair, FPAS_TYPE_INT64, FPAS_TYPE_INT64,
                                    FPAS_TYPE_INT64, FPAS_TYPE_INT64, pair, pair};
    const uint8_t roles[] = {FPAS_ROLE_BORROW, FPAS_ROLE_BORROW, FPAS_ROLE_PLACE, FPAS_ROLE_PLACE,
                              FPAS_ROLE_BORROW, FPAS_ROLE_BORROW, FPAS_ROLE_BORROW, FPAS_ROLE_BORROW};
    FpasField fields[] = {{.name = 0, .type = FPAS_TYPE_INT64}, {.name = 2, .type = FPAS_TYPE_INT64}};
    FpasTypeDescriptor types[] = {
        fixture.program.types[0],
        {.kind = FPAS_TYPE_KIND_RECORD, .as.record = {.name = 2, .field_count = 2, .fields = fields}},
        {.kind = FPAS_TYPE_KIND_CALLABLE, .as.callable = {
            .parameter_count = 2, .parameter_types = registers, .parameter_modes = modes}}
    };
    FpasInstruction steps[] = {
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_FIELD_PLACE, .a = 2},
        {.opcode = FPAS_OP_FIELD_PLACE, .a = 3, .c = 1},
        {.opcode = FPAS_OP_BORROW, .a = 4, .b = 2, .c = FPAS_MODE_VAR},
        {.opcode = FPAS_OP_BORROW, .a = 5, .b = 3, .c = FPAS_MODE_VAR},
        {.opcode = FPAS_OP_END_BORROW, .a = 5},
        {.opcode = FPAS_OP_END_BORROW, .a = 4},
        {.opcode = FPAS_OP_BORROW, .a = 6, .c = FPAS_MODE_VAR},
        {.opcode = FPAS_OP_BORROW, .a = 7, .b = 1, .c = FPAS_MODE_VAR},
        {.opcode = FPAS_OP_END_BORROW, .a = 7},
        {.opcode = FPAS_OP_END_BORROW, .a = 6},
        {.opcode = FPAS_OP_RETURN_VOID}
    };
    fixture.functions[1] = (FpasFunction){.signature = 2, .first_instruction = 1, .instruction_count = 11,
                                         .register_count = 8, .register_types = registers, .register_roles = roles};
    fixture.program.types = types;
    fixture.program.type_count = sizeof(types) / sizeof(*types);
    fixture.program.instructions = steps;
    fixture.program.instruction_count = sizeof(steps) / sizeof(*steps);
    if (!expect(&fixture, NULL))
        return false;
    steps[8].b = 0;
    if (!expect(&fixture, "Statically overlapping exclusive borrows"))
        return false;
    steps[8].b = 1;
    steps[2].c = 0;
    return expect(&fixture, "Statically overlapping exclusive borrows");
}

static bool borrowed_element(void)
{
    Fixture fixture;
    initialize(&fixture);
    enum { item = FPAS_FIRST_DESCRIPTOR + 1, array = FPAS_FIRST_DESCRIPTOR + 2 };
    const uint8_t mode = FPAS_MODE_RESOURCE;
    const FpasTypeId registers[] = {item, array, FPAS_TYPE_INT64, item, item};
    const uint8_t roles[] = {FPAS_ROLE_OWNER, FPAS_ROLE_OWNER, FPAS_ROLE_VALUE, FPAS_ROLE_BORROW, FPAS_ROLE_BORROW};
    FpasTypeDescriptor types[] = {
        fixture.program.types[0],
        {.kind = FPAS_TYPE_KIND_RECORD, .as.record = {.name = 2, .release_index = 2}},
        {.kind = FPAS_TYPE_KIND_ARRAY, .as.element = item},
        {.kind = FPAS_TYPE_KIND_CALLABLE, .as.callable = {
            .parameter_count = 1, .parameter_types = registers, .parameter_modes = &mode}}
    };
    const FpasConstant zero = {.type = FPAS_TYPE_INT64};
    FpasInstruction steps[] = {
        {.opcode = FPAS_OP_MAKE_AGGREGATE},
        {.opcode = FPAS_OP_MAKE_AGGREGATE, .a = 1, .c = 1},
        {.opcode = FPAS_OP_LOAD_CONST, .a = 2},
        {.opcode = FPAS_OP_GET_INDEX, .a = 3, .b = 1, .c = 2},
        {.opcode = FPAS_OP_BORROW, .a = 4, .b = 3, .c = FPAS_MODE_RESOURCE},
        {.opcode = FPAS_OP_END_BORROW, .a = 4},
        {.opcode = FPAS_OP_END_BORROW, .a = 3},
        {.opcode = FPAS_OP_DROP_OWNER, .a = 1},
        {.opcode = FPAS_OP_RETURN_VOID},
        {.opcode = FPAS_OP_RETURN_VOID}
    };
    fixture.functions[0] = (FpasFunction){.instruction_count = 9, .register_count = 5,
                                         .register_types = registers, .register_roles = roles};
    fixture.functions[1] = (FpasFunction){.signature = 3, .first_instruction = 9, .instruction_count = 1,
                                         .register_count = 1, .register_types = registers, .register_roles = roles + 3};
    fixture.program.constants = &zero;
    fixture.program.constant_count = 1;
    fixture.program.types = types;
    fixture.program.type_count = sizeof(types) / sizeof(*types);
    fixture.program.instructions = steps;
    fixture.program.instruction_count = sizeof(steps) / sizeof(*steps);
    if (!expect(&fixture, NULL))
        return false;
    const FpasInstruction argument = steps[4];
    steps[4] = steps[3];
    if (!expect(&fixture, "BORROW requires an empty borrow register"))
        return false;
    steps[4] = steps[7];
    if (!expect(&fixture, "A scoped or borrowed owner cannot be moved, dropped or returned"))
        return false;
    steps[4] = argument;
    steps[3].a = 0;
    return expect(&fixture, "Instruction operand has an incompatible register role");
}

int main(void)
{
    Fixture fixture;
    initialize(&fixture);
    return expect(&fixture, NULL) && names() && tables() && trace_points() && debug_bindings() &&
           runtime_hook_calls() && atomic_windows() && recursive_types() && forward_layouts() && repeated_borrows() &&
           forwarded_borrows() && borrowed_element() ? 0 : 1;
}
