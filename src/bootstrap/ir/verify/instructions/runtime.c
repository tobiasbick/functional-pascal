/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/instructions/instruction.h"

#include <stdlib.h>
#include <string.h>

/* Check the optional destination and every argument before indexing the register types. */
static const char *atomic_access(const FpasFunction *fn, FpasInstruction op)
{
    if (op.d == FPAS_ATOMIC_FENCE || op.d == FPAS_CPU_PAUSE)
        return op.a == FPAS_NONE && !op.b && !op.c ? NULL : "Fence and pause take no operands";
    if (op.d < FPAS_ATOMIC_LOAD || op.d > FPAS_ATOMIC_FETCH_ADD)
        return "Invalid ATOMIC operation";
    unsigned count = op.d == FPAS_ATOMIC_LOAD ? 2 : op.d == FPAS_ATOMIC_COMPARE_EXCHANGE ? 4 : 3;
    if (op.c != count || op.b > fn->register_count || count > fn->register_count - op.b)
        return "Invalid ATOMIC argument window";
    if (op.d == FPAS_ATOMIC_STORE ? op.a != FPAS_NONE :
        op.a >= fn->register_count || fpas_register_role(fn, op.a) != FPAS_ROLE_VALUE)
        return "Invalid ATOMIC destination";
    const FpasTypeId *types = fn->register_types;
    FpasTypeId number = types[op.d == FPAS_ATOMIC_STORE ? op.b + 2 : op.a];
    if (number != FPAS_TYPE_INT32 && number != FPAS_TYPE_UINT32 &&
        number != FPAS_TYPE_INT64 && number != FPAS_TYPE_UINT64)
        return "ATOMIC requires a 32-bit or 64-bit integer";
    for (unsigned i = 0; i < count; ++i) {
        FpasTypeId expected = i == 0 ? FPAS_TYPE_ADDRESS : i == 1 ? FPAS_TYPE_UINT64 : number;
        if (types[op.b + i] != expected || fpas_register_role(fn, op.b + i) != FPAS_ROLE_VALUE)
            return "Invalid ATOMIC argument type or role";
    }
    return NULL;
}

const char *fpas_verify_runtime_instruction(const FpasProgram *program, const FpasFunction *function,
                                             FpasInstruction instruction)
{
    const FpasTypeId *types = function->register_types;
    uint32_t a = instruction.a;
    uint32_t b = instruction.b;
    uint32_t c = instruction.c;
    switch (instruction.opcode) {
    case FPAS_OP_ATOMIC:
        return atomic_access(function, instruction);
    case FPAS_OP_ALLOC:
        return types[a] == FPAS_TYPE_ADDRESS && types[b] == FPAS_TYPE_UINT64 ?
               NULL : "ALLOC requires an address destination and a uint64 size";
    case FPAS_OP_FREE:
        return types[a] == FPAS_TYPE_ADDRESS ? NULL : "FREE requires an address";
    case FPAS_OP_LOAD_U64:
        return types[a] == FPAS_TYPE_UINT64 && types[b] == FPAS_TYPE_ADDRESS && types[c] == FPAS_TYPE_UINT64 ?
               NULL : "LOAD_U64 requires a uint64 destination, an address, and a uint64 offset";
    case FPAS_OP_STORE_U64:
        return types[a] == FPAS_TYPE_ADDRESS && types[b] == FPAS_TYPE_UINT64 && types[c] == FPAS_TYPE_UINT64 ?
               NULL : "STORE_U64 requires an address, a uint64 offset, and a uint64 value";
    case FPAS_OP_LOAD_U8:
        return types[a] == FPAS_TYPE_UINT8 && types[b] == FPAS_TYPE_ADDRESS && types[c] == FPAS_TYPE_UINT64 ?
               NULL : "LOAD_U8 requires a uint8 destination, an address, and a uint64 offset";
    case FPAS_OP_STORE_U8:
        return types[a] == FPAS_TYPE_ADDRESS && types[b] == FPAS_TYPE_UINT64 && types[c] == FPAS_TYPE_UINT8 ?
               NULL : "STORE_U8 requires an address, a uint64 offset, and a uint8 value";
    case FPAS_OP_LOAD_ADDRESS:
        return types[a] == FPAS_TYPE_ADDRESS && types[b] == FPAS_TYPE_ADDRESS && types[c] == FPAS_TYPE_UINT64 ?
               NULL : "LOAD_ADDRESS requires an address destination, an address base, and a uint64 offset";
    case FPAS_OP_STORE_ADDRESS:
        return types[a] == FPAS_TYPE_ADDRESS && types[b] == FPAS_TYPE_UINT64 && types[c] == FPAS_TYPE_ADDRESS ?
               NULL : "STORE_ADDRESS requires an address base, a uint64 offset, and an address value";
    case FPAS_OP_ZERO_MEMORY:
        return types[a] == FPAS_TYPE_ADDRESS && types[b] == FPAS_TYPE_UINT64 ?
               NULL : "ZERO_MEMORY requires an address and a uint64 size";
    case FPAS_OP_COPY_MEMORY:
        return types[a] == FPAS_TYPE_ADDRESS && types[b] == FPAS_TYPE_ADDRESS && types[c] == FPAS_TYPE_UINT64 ?
               NULL : "COPY_MEMORY requires two addresses and a uint64 size";
    case FPAS_OP_STATIC_TEXT:
        return types[a] == FPAS_TYPE_ADDRESS && b < program->string_count && program->strings[b].usable_name ?
               NULL : "STATIC_TEXT requires an address destination and a nonempty text without NUL";
    case FPAS_OP_RUNTIME_SERVICE:
        if (c != 0 && c != 1 && c != 4 && c != 14 && c != 19 && c != 26 && c != 29)
            return "Unknown RUNTIME_SERVICE id";
        if ((function->flags & FPAS_FUNCTION_RUNTIME) == 0 || types[a] != FPAS_TYPE_UINT64 ||
            b > function->register_count || function->register_count - b < 4) {
            return "RUNTIME_SERVICE requires a runtime routine and four uint64 arguments";
        }
        for (uint32_t i = 0; i < 4; ++i) {
            if (types[b + i] != FPAS_TYPE_UINT64) {
                return "RUNTIME_SERVICE arguments must be uint64";
            }
        }
        return NULL;
    case FPAS_OP_SSE32: {
        const uint32_t operation = instruction.d;
        return (function->flags & FPAS_FUNCTION_RUNTIME) != 0 &&
               types[a] == FPAS_TYPE_UINT64 && types[b] == FPAS_TYPE_UINT64 && types[c] == FPAS_TYPE_UINT64 &&
               (operation == 0 || operation == FPAS_OP_ADD || operation == FPAS_OP_SUB ||
                operation == FPAS_OP_MUL || operation == FPAS_OP_DIV) ?
               NULL : "SSE32 requires a runtime routine, uint64 registers, and a valid operation";
    }
    case FPAS_OP_INVOKE_NATIVE:
        return (function->flags & FPAS_FUNCTION_RUNTIME) != 0 &&
               types[a] == FPAS_TYPE_UINT64 && types[b] == FPAS_TYPE_ADDRESS &&
               types[c] == FPAS_TYPE_ADDRESS && types[instruction.d] == FPAS_TYPE_UINT64 ?
               NULL : "INVOKE_NATIVE requires a runtime routine, two address operands, and a uint64 closure";
    case FPAS_OP_RUNTIME_STACK:
        return (function->flags & FPAS_FUNCTION_RUNTIME) != 0 && types[a] == FPAS_TYPE_ADDRESS &&
               b != 0 && b <= FPAS_RUNTIME_STACK_LIMIT && b % 8 == 0 ?
               NULL : "RUNTIME_STACK requires a runtime routine, an address destination, and aligned storage";
    case FPAS_OP_RUNTIME_IMAGE:
        return (function->flags & FPAS_FUNCTION_RUNTIME) != 0 && types[a] == FPAS_TYPE_ADDRESS &&
               (b == FPAS_IMAGE_STORAGE ? c != 0 && c <= FPAS_RUNTIME_STACK_LIMIT && c % 8 == 0 :
                b <= FPAS_IMAGE_FRAME_POINTER && c == 0) ?
               NULL : "RUNTIME_IMAGE requires a runtime routine, an address destination, and a valid image reference";
    case FPAS_OP_RAW_ABORT:
        return (function->flags & FPAS_FUNCTION_RUNTIME) != 0 ? NULL : "RAW_ABORT requires a runtime routine";
    case FPAS_OP_RUNTIME_CALLBACK:
        if ((function->flags & FPAS_FUNCTION_RUNTIME) == 0 || types[a] != FPAS_TYPE_ADDRESS) {
            return "RUNTIME_CALLBACK requires a runtime routine and an address destination";
        }
        return b < program->function_count && (program->functions[b].flags & FPAS_FUNCTION_RUNTIME) != 0 ?
               NULL : "RUNTIME_CALLBACK requires a runtime target";
    default:
        return "Unknown runtime instruction";
    }
}

static bool raw_scalar(FpasTypeId id)
{
    return id == FPAS_TYPE_BOOLEAN || id == FPAS_TYPE_ADDRESS ||
           (id >= FPAS_TYPE_INT8 && id <= FPAS_TYPE_INT64) ||
           (id >= FPAS_TYPE_UINT8 && id <= FPAS_TYPE_UINT64);
}

/* Report whether a C import signature uses only value parameters of raw scalar types. */
static bool raw_signature(const FpasSignature *signature)
{
    if (signature->result_type != FPAS_TYPE_VOID && !raw_scalar(signature->result_type)) {
        return false;
    }
    for (uint32_t index = 0; index < signature->parameter_count; ++index) {
        if (!raw_scalar(signature->parameter_types[index]) ||
            fpas_parameter_mode(signature, index) != FPAS_MODE_VALUE) {
            return false;
        }
    }
    return true;
}

static bool allowed_operation(uint16_t opcode)
{
    switch (opcode) {
    case FPAS_OP_LOAD_CONST:
    case FPAS_OP_COPY:
    case FPAS_OP_ADD:
    case FPAS_OP_SUB:
    case FPAS_OP_MUL:
    case FPAS_OP_NEG:
    case FPAS_OP_IDIV:
    case FPAS_OP_MOD:
    case FPAS_OP_COMPARE:
    case FPAS_OP_CONVERT:
    case FPAS_OP_BOOL_NOT:
    case FPAS_OP_BIT_AND:
    case FPAS_OP_BIT_OR:
    case FPAS_OP_BIT_XOR:
    case FPAS_OP_BIT_NOT:
    case FPAS_OP_SHL:
    case FPAS_OP_SHR:
    case FPAS_OP_JUMP:
    case FPAS_OP_BRANCH:
    case FPAS_OP_RETURN:
    case FPAS_OP_RETURN_VOID:
    case FPAS_OP_CALL:
    case FPAS_OP_ALLOC:
    case FPAS_OP_FREE:
    case FPAS_OP_LOAD_U64:
    case FPAS_OP_STORE_U64:
    case FPAS_OP_LOAD_U8:
    case FPAS_OP_STORE_U8:
    case FPAS_OP_LOAD_ADDRESS:
    case FPAS_OP_STORE_ADDRESS:
    case FPAS_OP_ZERO_MEMORY:
    case FPAS_OP_COPY_MEMORY:
    case FPAS_OP_RUNTIME_SERVICE:
    case FPAS_OP_ATOMIC:
    case FPAS_OP_STATIC_TEXT:
    case FPAS_OP_RUNTIME_CALLBACK:
    case FPAS_OP_SSE32:
    case FPAS_OP_INVOKE_NATIVE:
    case FPAS_OP_RUNTIME_STACK:
    case FPAS_OP_RUNTIME_IMAGE:
    case FPAS_OP_RAW_ABORT:
    case FPAS_OP_CLEAR:
    case FPAS_OP_CALL_C:
        return true;
    default:
        return false;
    }
}

/* Each row starts with the result, followed by up to four input contracts. */
typedef enum {
    PART_End, PART_Void, PART_Flag, PART_ByteValue, PART_Word, PART_Address, PART_View,
    PART_BorrowBits, PART_NewBits, PART_Resource, PART_Output, PART_Fields,
    PART_Window, PART_Selected
} ContractPart;

static const ContractPart contracts[][5] = {
    { PART_End },
#include "runtime_contracts.inc"
};
_Static_assert(sizeof contracts / sizeof contracts[0] == FPAS_RUNTIME_ENTRY_MAX + 1,
               "Every runtime entry needs an ownership contract");

static bool fits_part(ContractPart part, FpasTypeId type)
{
    switch (part) {
    case PART_Void: return type == FPAS_TYPE_VOID;
    case PART_Flag: return type == FPAS_TYPE_BOOLEAN;
    case PART_ByteValue: return type == FPAS_TYPE_UINT8;
    case PART_Word:
    case PART_BorrowBits:
    case PART_NewBits:
    case PART_Selected:
        return type == FPAS_TYPE_UINT64;
    case PART_Address:
    case PART_View:
    case PART_Resource:
    case PART_Output:
    case PART_Fields:
    case PART_Window:
        return type == FPAS_TYPE_ADDRESS;
    default:
        return false;
    }
}

bool fpas_runtime_entry_matches(const FpasSignature *signature, uint32_t entry)
{
    if (entry == 0 || entry > FPAS_RUNTIME_ENTRY_MAX || signature->parameter_count > 4 ||
        signature->parameter_types == NULL) {
        return false;
    }
    const ContractPart *parts = contracts[entry];
    if (!fits_part(parts[0], signature->result_type)) {
        return false;
    }
    for (uint32_t index = 0; index < signature->parameter_count; ++index) {
        if (fpas_parameter_mode(signature, index) != FPAS_MODE_VALUE ||
            !fits_part(parts[index + 1], signature->parameter_types[index])) {
            return false;
        }
    }
    return signature->parameter_count == 4 || parts[signature->parameter_count + 1] == PART_End;
}

const char *fpas_verify_runtime_routine(const FpasProgram *program, const FpasFunction *function)
{
    if (function == &program->functions[program->entry]) {
        return "The program entry cannot be a runtime routine";
    }
    if (function->capture_count != 0) {
        return "A runtime routine cannot capture a value";
    }
    const FpasSignature *signature = &program->types[function->signature].as.callable;
    if (signature->result_type != FPAS_TYPE_VOID && !raw_scalar(signature->result_type)) {
        return "A runtime routine requires an untraced integer, boolean or address";
    }
    for (uint32_t index = 0; index < signature->parameter_count; ++index) {
        if (fpas_parameter_mode(signature, index) != FPAS_MODE_VALUE) {
            return "A runtime routine requires value parameters";
        }
    }
    for (uint32_t index = 0; index < function->register_count; ++index) {
        if (fpas_register_role(function, index) != FPAS_ROLE_VALUE) {
            return "A runtime routine requires value parameters";
        }
        if (!raw_scalar(function->register_types[index])) {
            return "A runtime routine requires an untraced integer, boolean or address";
        }
    }
    uint32_t entry = fpas_function_entry(function->flags);
    if (entry != 0 && !fpas_runtime_entry_matches(signature, entry)) {
        return "Runtime.Entry does not match the import signature";
    }
    uint32_t stack = 0;
    const FpasInstruction *instructions = program->instructions + function->first_instruction;
    for (uint32_t pc = 0; pc < function->instruction_count; ++pc) {
        FpasInstruction instruction = instructions[pc];
        if (!allowed_operation(instruction.opcode)) {
            return "A runtime routine cannot use a managed operation";
        }
        if (instruction.opcode == FPAS_OP_RUNTIME_STACK) {
            if (instruction.b > FPAS_RUNTIME_STACK_LIMIT - stack) {
                return "A runtime routine can reserve at most 16384 stack bytes";
            }
            stack += instruction.b;
        }
        if (instruction.opcode == FPAS_OP_CALL &&
            (instruction.b >= program->function_count ||
             (program->functions[instruction.b].flags & FPAS_FUNCTION_RUNTIME) == 0)) {
            return "A runtime routine cannot call an ordinary routine";
        }
        if (instruction.opcode == FPAS_OP_CALL_C &&
            (instruction.b >= program->c_import_count ||
             !raw_signature(&program->types[program->c_imports[instruction.b].signature].as.callable))) {
            return "A runtime routine passes only untraced integers, Booleans and addresses to C";
        }
    }
    return NULL;
}

static FpasDiagnostic accepted(void)
{
    return (FpasDiagnostic){FPAS_OK, FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, NULL, NULL};
}

static FpasDiagnostic rejected(size_t function, const char *message)
{
    return (FpasDiagnostic){FPAS_INVALID_PROGRAM, function, FPAS_NO_INSTRUCTION, message, NULL};
}

enum { USE_ALLOCATE = 1, USE_FREE = 2 };

/* Find the raw memory operations reachable from one hook through calls and callbacks. */
static unsigned memory_uses(const FpasProgram *program, uint32_t root, uint8_t *visited, uint32_t *pending)
{
    memset(visited, 0, program->function_count);
    visited[root] = 1;
    pending[0] = root;
    size_t count = 1;
    unsigned uses = 0;
    while (count != 0) {
        const FpasFunction *function = &program->functions[pending[--count]];
        const FpasInstruction *instructions = program->instructions + function->first_instruction;
        for (uint32_t pc = 0; pc < function->instruction_count; ++pc) {
            FpasInstruction instruction = instructions[pc];
            if (instruction.opcode == FPAS_OP_ALLOC) {
                uses |= USE_ALLOCATE;
            } else if (instruction.opcode == FPAS_OP_FREE) {
                uses |= USE_FREE;
            } else if ((instruction.opcode == FPAS_OP_CALL || instruction.opcode == FPAS_OP_RUNTIME_CALLBACK) &&
                       !visited[instruction.b]) {
                visited[instruction.b] = 1;
                pending[count++] = instruction.b;
            }
        }
    }
    return uses;
}

FpasDiagnostic fpas_verify_runtime_entries(const FpasProgram *program)
{
    bool seen[FPAS_RUNTIME_ENTRY_MAX + 1] = {0};
    FpasDiagnostic result = accepted();
    size_t allocate_using_free = FPAS_NO_INDEX;
    bool free_uses_allocate = false;
    uint8_t *visited = NULL;
    uint32_t *pending = NULL;
    size_t count = program->function_count;
    for (size_t index = 0; index < count; ++index) {
        uint32_t entry = fpas_function_entry(program->functions[index].flags);
        if (entry == 0) {
            continue;
        }
        if (seen[entry]) {
            result = rejected(index, "A runtime entry is bound more than once");
            break;
        }
        seen[entry] = true;
        bool allocator = entry == FPAS_RUNTIME_ENTRY_RAW_ALLOCATE;
        if (!allocator && entry != FPAS_RUNTIME_ENTRY_RAW_FREE) {
            continue;
        }
        if (visited == NULL) {
            size_t budget = FPAS_METADATA_LIMIT - program->type_count;
            if (count <= budget / (sizeof(*visited) + sizeof(*pending))) {
                visited = malloc(count * sizeof(*visited));
                pending = malloc(count * sizeof(*pending));
            }
            if (visited == NULL || pending == NULL) {
                result = (FpasDiagnostic){FPAS_INVALID_IMAGE, FPAS_NO_INDEX, FPAS_NO_INSTRUCTION,
                                          "Could not allocate verifier state", "metadata"};
                break;
            }
        }
        unsigned uses = memory_uses(program, (uint32_t)index, visited, pending);
        bool calls_import = allocator ? (uses & USE_ALLOCATE) != 0 : (uses & USE_FREE) != 0;
        if (calls_import) {
            result = rejected(index, "A runtime entry cannot call itself");
            break;
        }
        if (allocator && (uses & USE_FREE) != 0) {
            allocate_using_free = index;
        } else if (!allocator && (uses & USE_ALLOCATE) != 0) {
            free_uses_allocate = true;
        }
    }
    if (result.code == FPAS_OK && free_uses_allocate && allocate_using_free != FPAS_NO_INDEX) {
        result = rejected(allocate_using_free, "Runtime entries cannot call each other recursively");
    }
    free(pending);
    free(visited);
    return result;
}
