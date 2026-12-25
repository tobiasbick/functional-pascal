/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/ownership.h"
#include "verify/instructions/collections.h"
#include "verify/layout/types.h"

#include <string.h>

const char *fpas_verify_owner_instruction(const FpasProgram *program, const FpasFunction *function,
                                            FpasInstruction instruction, const uint8_t *layouts)
{
    uint32_t a = instruction.a;
    uint32_t b = instruction.b;
    if (instruction.opcode == FPAS_OP_CLEANUP_POP) {
        return a <= function->register_count ? NULL : "CLEANUP_POP count exceeds the frame";
    }
    FpasRegisterRole role = fpas_register_role(function, a);
    switch (instruction.opcode) {
    case FPAS_OP_APPEND_OWNED: {
        const FpasTypeId *types = function->register_types;
        uint32_t c = instruction.c;
        const FpasTypeDescriptor *array = fpas_type_descriptor(program->types, program->type_count, types[a]);
        return role == FPAS_ROLE_OWNER && fpas_register_role(function, b) == FPAS_ROLE_OWNER &&
               fpas_register_role(function, c) == FPAS_ROLE_OWNER && b != c &&
               types[a] == types[b] && array != NULL && array->kind == FPAS_TYPE_KIND_ARRAY &&
               array->as.element == types[c] && fpas_layout_owns(layouts, types[c]) ?
               NULL : "APPEND_OWNED requires distinct owners of matching array and element types";
    }
    case FPAS_OP_MOVE_OWNED:
        return role == FPAS_ROLE_OWNER && fpas_register_role(function, b) == FPAS_ROLE_OWNER &&
               function->register_types[a] == function->register_types[b] ?
               NULL : "MOVE_OWNED requires owner registers of the same type";
    case FPAS_OP_CLEANUP_PUSH:
    case FPAS_OP_DROP_OWNER:
        return role == FPAS_ROLE_OWNER ? NULL : "Cleanup requires an owner register";
    case FPAS_OP_BORROW: {
        FpasRegisterRole source = fpas_register_role(function, b);
        return role == FPAS_ROLE_BORROW && (source == FPAS_ROLE_OWNER || source == FPAS_ROLE_BORROW) &&
               function->register_types[a] == function->register_types[b] &&
               fpas_layout_owns(layouts, function->register_types[b]) ?
               NULL : "A resource borrow requires matching owner and borrow types";
    }
    case FPAS_OP_TAKE_FIELD: {
        const FpasTypeDescriptor *source = fpas_type_descriptor(program->types, program->type_count,
                                                                    function->register_types[b]);
        return role == FPAS_ROLE_OWNER && fpas_register_role(function, b) == FPAS_ROLE_OWNER &&
               fpas_verify_field(source, instruction.c, function->register_types[a]) ?
               NULL : "TAKE_FIELD requires matching owner registers and an owned field";
    }
    case FPAS_OP_RAISE:
        if (b == FPAS_ASSERTION_FAILURE && role == FPAS_ROLE_VALUE) {
            FpasTypeId id = function->register_types[a];
            const FpasTypeDescriptor *payload = fpas_type_descriptor(program->types, program->type_count, id);
            if (id == FPAS_TYPE_STRING ||
                (payload != NULL && payload->kind == FPAS_TYPE_KIND_RECORD &&
                 !fpas_layout_owns(layouts, id) && payload->as.record.field_count == 3 &&
                 payload->as.record.fields[0].type == FPAS_TYPE_STRING)) {
                return NULL;
            }
            return "An assertion requires a message or a message and two values";
        }
        return role == FPAS_ROLE_VALUE && function->register_types[a] == FPAS_TYPE_STRING &&
               (b == FPAS_PANIC || b == FPAS_CONTRACT_FAILURE || b == FPAS_REPORTED_FAILURE ||
                b == FPAS_REPORTED_ERROR) ?
               NULL : "RAISE requires a string and a supported failure code";
    default:
        return "Unknown ownership instruction";
    }
}

static bool live(const uint8_t *slots, uint32_t reg)
{
    return (slots[reg / 8] & (1u << (reg % 8))) != 0;
}

static bool scoped(const uint32_t *state, uint32_t owner, size_t *work)
{
    for (uint32_t index = 1; index <= state[0] && *work != 0; ++index) {
        --*work;
        if (state[index] == owner) {
            return true;
        }
    }
    return false;
}

static bool borrowed(const uint32_t *origins, uint32_t count, uint32_t owner, size_t *work)
{
    for (uint32_t index = 0; index < count && *work != 0; ++index) {
        --*work;
        if (origins[index] == owner + 1) {
            return true;
        }
    }
    return false;
}

bool fpas_moved_field_layout(const FpasProgram *program, const FpasFunction *function,
                                size_t *offsets, size_t capacity, size_t *work)
{
    size_t used = 0;
    for (uint32_t reg = 0; reg < function->register_count; ++reg) {
        if (*work == 0) {
            return false;
        }
        --*work;
        offsets[reg] = used;
        if (fpas_register_role(function, reg) != FPAS_ROLE_OWNER) {
            continue;
        }
        const FpasTypeDescriptor *type =
            fpas_type_descriptor(program->types, program->type_count, function->register_types[reg]);
        uint32_t tags = type->kind == FPAS_TYPE_KIND_RECORD ? 1 : fpas_variant_count(type);
        if (tags >= *work) {
            *work = 0;
            return false;
        }
        *work -= tags;
        uint32_t fields = 0;
        for (uint32_t tag = 0; tag < tags; ++tag) {
            uint32_t count = fpas_field_count(type, tag);
            if (count > fields) {
                fields = count;
            }
        }
        size_t words = fields / 32 + (fields % 32 != 0 ? 1u : 0u);
        if (words > capacity - used) {
            return false;
        }
        used += words;
    }
    offsets[function->register_count] = used;
    return true;
}

static bool incomplete(const uint32_t *fields, const size_t *offsets, uint32_t slot, size_t *work)
{
    if (offsets != NULL) {
        for (size_t word = offsets[slot]; word < offsets[slot + 1] && *work != 0; ++word) {
            --*work;
            if (fields[word] != 0) {
                return true;
            }
        }
    }
    return false;
}

static void clear_fields(uint32_t *fields, const size_t *offsets, uint32_t slot, size_t *work)
{
    if (offsets != NULL) {
        size_t words = offsets[slot + 1] - offsets[slot];
        if (words == 0) {
            return;
        }
        if (words >= *work) {
            *work = 0;
            return;
        }
        *work -= words;
        memset(fields + offsets[slot], 0, words * sizeof(*fields));
    }
}

static bool transferable(const FpasFunction *function, uint32_t slot, const uint32_t *state,
                         const uint32_t *origins, const uint32_t *fields, const size_t *offsets, size_t *work)
{
    return !scoped(state, slot, work) && !borrowed(origins, function->register_count, slot, work) &&
           !incomplete(fields, offsets, slot, work);
}

static const char *transfer_inputs(const FpasFunction *function, FpasRegisterAccess access,
                                   uint8_t *initialized, const uint32_t *state, const uint32_t *origins,
                                   const uint32_t *fields, const size_t *offsets, size_t *work)
{
    for (uint32_t index = 0; index < access.count; ++index) {
        uint32_t slot = access.first + index;
        if (fpas_register_role(function, slot) != FPAS_ROLE_OWNER) {
            continue;
        }
        if (!transferable(function, slot, state, origins, fields, offsets, work)) {
            return "A constructor needs complete unscoped, unborrowed owners";
        }
        initialized[slot / 8] &= (uint8_t)~(1u << (slot % 8));
        if (*work == 0) {
            break;
        }
    }
    return NULL;
}

const char *fpas_owner_flow(const FpasFunction *function, FpasInstruction instruction,
                               uint8_t *initialized, uint32_t *state, const size_t *offsets, size_t *work)
{
    if (state == NULL) {
        return instruction.opcode == FPAS_OP_CLEANUP_POP && instruction.a != 0 ?
               "CLEANUP_POP exceeds the active scope stack" : NULL;
    }
    uint32_t a = instruction.a;
    uint32_t b = instruction.b;
    FpasRegisterAccess access = fpas_register_access(instruction);
    if (access.write != FPAS_NONE && fpas_register_role(function, access.write) == FPAS_ROLE_OWNER &&
        live(initialized, access.write)) {
        return "Instruction would overwrite a live owner";
    }

    uint32_t *origins = state + 1 + function->register_count;
    uint32_t *fields = origins + function->register_count;
    switch (instruction.opcode) {
    case FPAS_OP_GET_FIELD:
    case FPAS_OP_GET_INDEX:
    case FPAS_OP_BORROW:
        if (fpas_register_role(function, a) == FPAS_ROLE_BORROW &&
            (instruction.opcode != FPAS_OP_BORROW || instruction.c == FPAS_MODE_RESOURCE)) {
            if (incomplete(fields, offsets, b, work)) {
                return "Cannot borrow an owner with a moved field";
            }
            if (*work == 0) {
                return NULL;
            }
            origins[a] = fpas_register_role(function, b) == FPAS_ROLE_OWNER ? b + 1 : origins[b];
        }
        break;
    case FPAS_OP_END_BORROW:
        origins[a] = 0;
        break;
    case FPAS_OP_MAKE_AGGREGATE:
    case FPAS_OP_MAKE_VARIANT:
        return transfer_inputs(function, access, initialized, state, origins, fields, offsets, work);
    case FPAS_OP_APPEND_OWNED: {
        uint32_t c = instruction.c;
        if (!transferable(function, b, state, origins, fields, offsets, work) ||
            !transferable(function, c, state, origins, fields, offsets, work)) {
            return "APPEND_OWNED requires complete unscoped, unborrowed owners";
        }
        if (*work == 0) {
            return NULL;
        }
        initialized[b / 8] &= (uint8_t)~(1u << (b % 8));
        initialized[c / 8] &= (uint8_t)~(1u << (c % 8));
        break;
    }
    case FPAS_OP_TAKE_FIELD: {
        if (scoped(state, b, work) || borrowed(origins, function->register_count, b, work)) {
            return "TAKE_FIELD requires an unscoped, unborrowed owner";
        }
        if (*work == 0) {
            return NULL;
        }
        uint32_t *word = &fields[offsets[b] + instruction.c / 32];
        uint32_t bit = UINT32_C(1) << (instruction.c % 32);
        if ((*word & bit) != 0) {
            return "TAKE_FIELD cannot move a field twice";
        }
        *word |= bit;
        break;
    }
    case FPAS_OP_CLEANUP_PUSH:
        if (scoped(state, a, work)) {
            return "Owner already has a scoped cleanup";
        }
        if (*work == 0) {
            return NULL;
        }
        if (state[0] >= function->register_count) {
            return "CLEANUP_PUSH exceeds the frame";
        }
        state[++state[0]] = a;
        break;
    case FPAS_OP_CLEANUP_POP:
        if (a > state[0]) {
            return "CLEANUP_POP exceeds the active scope stack";
        }
        while (a != 0) {
            uint32_t slot = state[state[0]];
            if (borrowed(origins, function->register_count, slot, work)) {
                return "Cleanup would release a borrowed owner";
            }
            if (*work == 0) {
                break;
            }
            initialized[slot / 8] &= (uint8_t)~(1u << (slot % 8));
            clear_fields(fields, offsets, slot, work);
            state[state[0]--] = 0;
            --a;
            if (*work == 0) {
                break;
            }
        }
        break;
    case FPAS_OP_MOVE_OWNED:
    case FPAS_OP_DROP_OWNER:
    case FPAS_OP_RETURN: {
        uint32_t slot = instruction.opcode == FPAS_OP_MOVE_OWNED ? b : a;
        if (fpas_register_role(function, slot) == FPAS_ROLE_OWNER &&
            (scoped(state, slot, work) || borrowed(origins, function->register_count, slot, work))) {
            return "A scoped or borrowed owner cannot be moved, dropped or returned";
        }
        if (*work == 0) {
            return NULL;
        }
        if (instruction.opcode == FPAS_OP_MOVE_OWNED && offsets != NULL) {
            size_t words = offsets[b + 1] - offsets[b];
            if (words != 0) {
                if (words >= *work) {
                    *work = 0;
                    return NULL;
                }
                *work -= words;
                memcpy(fields + offsets[a], fields + offsets[b], words * sizeof(*fields));
                clear_fields(fields, offsets, b, work);
            }
        } else if (instruction.opcode == FPAS_OP_DROP_OWNER) {
            clear_fields(fields, offsets, a, work);
        } else if (instruction.opcode == FPAS_OP_RETURN && incomplete(fields, offsets, a, work)) {
            return "Cannot return an owner with a moved field";
        }
        break;
    }
    default: break;
    }
    return NULL;
}
