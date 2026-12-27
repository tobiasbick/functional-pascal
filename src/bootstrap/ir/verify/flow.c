/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/flow.h"
#include "verify/instructions/instruction.h"
#include "verify/ownership.h"
#include "verify/places.h"

#include <stdlib.h>
#include <string.h>

static FpasDiagnostic diagnostic(FpasCode code, size_t function, size_t instruction,
                                    const char *message, const char *limit)
{
    return (FpasDiagnostic){code, function, instruction, message, limit};
}

static FpasDiagnostic invalid(size_t function, size_t instruction, const char *message)
{
    return diagnostic(FPAS_INVALID_PROGRAM, function, instruction, message, NULL);
}

typedef struct {
    uint32_t first;
    bool reached;
    bool queued;
} Block;

static bool initialized(const uint8_t *state, uint32_t reg)
{
    return (state[reg / 8] & (1u << (reg % 8))) != 0;
}

static void initialize(uint8_t *state, uint32_t reg)
{
    state[reg / 8] |= (uint8_t)(1u << (reg % 8));
}

static const char *transfer(const FpasProgram *program, const FpasFunction *function, uint8_t *state, uint32_t *ownership,
                            FpasInstruction instruction, const size_t *field_offsets, size_t *work)
{
    if (instruction.opcode == FPAS_OP_RUN_GRAPH) {
        const FpasGraph *graph = &program->graphs[instruction.a];
        for (uint32_t slot = 0; slot < graph->capture_count; ++slot) {
            if (!initialized(state, instruction.b + slot)) {
                return "RUN_GRAPH reads an uninitialized capture register";
            }
        }
        for (uint32_t slot = 0; slot < graph->node_count; ++slot) {
            initialize(state, instruction.c + slot);
        }
        return NULL;
    }
    FpasRegisterAccess access = fpas_register_access(instruction);
    const uint32_t operands[] = {instruction.a, instruction.b, instruction.c, instruction.d};
    for (uint8_t index = 0; index < 4; ++index) {
        if ((access.read_mask & (1u << index)) != 0 && !initialized(state, operands[index])) {
            return "Instruction reads an uninitialized register";
        }
    }
    for (uint32_t slot = 0; slot < access.count; ++slot) {
        if (!initialized(state, access.first + slot)) {
            return "Instruction reads an uninitialized register";
        }
    }
    if ((instruction.opcode == FPAS_OP_BORROW ||
         ((instruction.opcode == FPAS_OP_GET_FIELD || instruction.opcode == FPAS_OP_GET_INDEX) &&
          fpas_register_role(function, instruction.a) == FPAS_ROLE_BORROW)) &&
        initialized(state, instruction.a)) {
        return "BORROW requires an empty borrow register";
    }
    if (ownership != NULL || instruction.opcode == FPAS_OP_CLEANUP_POP) {
        const char *error = fpas_owner_flow(function, instruction, state, ownership, field_offsets, work);
        if (error != NULL) {
            return error;
        }
    }
    if (access.clear != FPAS_NONE) {
        state[access.clear / 8] &= (uint8_t)~(1u << (access.clear % 8));
    }
    if (access.write != FPAS_NONE) {
        initialize(state, access.write);
    }
    return NULL;
}

static bool ends_block(uint16_t opcode)
{
    return opcode == FPAS_OP_RETURN || opcode == FPAS_OP_RETURN_VOID ||
           opcode == FPAS_OP_RAISE || opcode == FPAS_OP_RAW_ABORT ||
           opcode == FPAS_OP_JUMP || opcode == FPAS_OP_BRANCH;
}

/* Reserve 0 as the sentinel for helper budget exhaustion. */
static bool charge(size_t *remaining, size_t amount)
{
    if (amount >= *remaining) {
        *remaining = 0;
        return false;
    }
    *remaining -= amount;
    return true;
}

static size_t window_size(const FpasProgram *program, FpasInstruction instruction)
{
    switch (instruction.opcode) {
    case FPAS_OP_CALL:
    case FPAS_OP_CALL_VALUE:
    case FPAS_OP_HOST_CALL:
    case FPAS_OP_CALL_C:
    case FPAS_OP_MAKE_CLOSURE:
    case FPAS_OP_MAKE_VARIANT: return instruction.d;
    case FPAS_OP_ATOMIC:
    case FPAS_OP_MAKE_AGGREGATE: return instruction.c;
    case FPAS_OP_RUN_GRAPH: {
        const FpasGraph *graph = &program->graphs[instruction.a];
        return (size_t)graph->capture_count + graph->node_count;
    }
    default: return 0;
    }
}

static FpasDiagnostic verify_flow(const FpasProgram *program, size_t index, const uint32_t *map,
                                    Block *blocks, size_t count, uint8_t *states, uint8_t *current,
                                    uint32_t *pending, size_t width, size_t *work,
                                    uint8_t *borrow_slots, uint32_t *ownership, size_t owner_width, const size_t *field_offsets)
{
    const FpasFunction *function = &program->functions[index];
    const FpasInstruction *instructions = program->instructions + function->first_instruction;
    uint32_t inputs = function->capture_count + program->types[function->signature].as.callable.parameter_count;
    for (uint32_t input = 0; input < inputs; ++input) {
        initialize(states, input);
    }

    if (function->register_roles != NULL) {
        for (uint32_t reg = 0; reg < function->register_count; ++reg) {
            if (fpas_register_role(function, reg) == FPAS_ROLE_BORROW && reg >= inputs) {
                initialize(borrow_slots, reg);
            } else if (fpas_register_role(function, reg) == FPAS_ROLE_OWNER) {
                initialize(borrow_slots + width, reg);
            }
        }
    }

    uint32_t *owner_current = ownership == NULL ? NULL : ownership + count * owner_width;

    blocks[0].reached = blocks[0].queued = true;
    size_t pending_count = 1;
    pending[0] = 0;
    while (pending_count != 0) {
        uint32_t id = pending[--pending_count];
        Block *block = &blocks[id];
        block->queued = false;
        uint32_t end = id + 1 < count ? blocks[id + 1].first : function->instruction_count;
        if (!charge(work, width + owner_width * sizeof(uint32_t) + end - block->first)) {
            return diagnostic(FPAS_INVALID_IMAGE, index, block->first, "Verification work limit exhausted", "verification");
        }
        memcpy(current, states + (size_t)id * width, width);
        if (owner_current != NULL) {
            memcpy(owner_current, ownership + (size_t)id * owner_width, owner_width * sizeof(*owner_current));
        }
        uint32_t first_borrow = block->first;
        for (uint32_t pc = block->first; pc < end; ++pc) {
            if (!charge(work, window_size(program, instructions[pc]))) {
                return diagnostic(FPAS_INVALID_IMAGE, index, pc, "Verification work limit exhausted", "verification");
            }
            if (instructions[pc].opcode == FPAS_OP_BORROW && instructions[pc].c == FPAS_MODE_VAR) {
                if (fpas_provable_overlap(instructions, inputs, block->first, pc, current, &first_borrow, work)) {
                    return invalid(index, pc, "Statically overlapping exclusive borrows");
                }
                if (*work == 0) {
                    return diagnostic(FPAS_INVALID_IMAGE, index, pc,
                                      "Verification work limit exhausted", "verification");
                }
            }
            const char *error = transfer(program, function, current, owner_current, instructions[pc], field_offsets, work);
            if (*work == 0) {
                return diagnostic(FPAS_INVALID_IMAGE, index, pc, "Verification work limit exhausted", "verification");
            }
            if (error != NULL) {
                return invalid(index, pc, error);
            }
        }

        FpasInstruction last = instructions[end - 1];
        uint32_t successors[2] = {end, 0};
        size_t edges = 1;
        switch (last.opcode) {
        case FPAS_OP_RAISE:
        case FPAS_OP_RAW_ABORT: edges = 0; break;
        case FPAS_OP_RETURN:
        case FPAS_OP_RETURN_VOID:
            if (function->register_roles != NULL) {
                if (!charge(work, width)) {
                    return diagnostic(FPAS_INVALID_IMAGE, index, end - 1,
                                      "Verification work limit exhausted", "verification");
                }
                for (size_t byte = 0; byte < width; ++byte) {
                    if ((current[byte] & borrow_slots[byte]) != 0) {
                        return invalid(index, end - 1, "A local borrow is still active on return");
                    }
                }
            }
            edges = 0;
            break;
        case FPAS_OP_JUMP: successors[0] = last.a; break;
        case FPAS_OP_BRANCH: successors[0] = last.b; successors[1] = last.c; edges = 2; break;
        default: break;
        }
        if (!charge(work, edges * (width + owner_width * sizeof(uint32_t)))) {
            return diagnostic(FPAS_INVALID_IMAGE, index, end - 1, "Verification work limit exhausted", "verification");
        }
        for (size_t edge = 0; edge < edges; ++edge) {
            uint32_t successor = successors[edge];
            if (successor >= function->instruction_count) {
                return invalid(index, end - 1, "Control-flow successor is out of range");
            }
            uint32_t target = map[successor];
            if (target >= count) {
                return invalid(index, end - 1, "Control-flow block is out of range");
            }
            Block *next = &blocks[target];
            uint8_t *incoming = states + (size_t)target * width;
            bool changed = !next->reached;
            if (owner_current != NULL) {
                uint32_t *owner_incoming = ownership + (size_t)target * owner_width;
                size_t bytes = owner_width * sizeof(*owner_current);
                if (!next->reached) {
                    memcpy(owner_incoming, owner_current, bytes);
                } else if (memcmp(owner_incoming, owner_current, bytes) != 0) {
                    return invalid(index, end - 1, "Scoped owners or shared borrow origins differ at a control-flow join");
                }
            }
            if (!next->reached) {
                memcpy(incoming, current, width);
                next->reached = true;
            } else {
                for (size_t byte = 0; byte < width; ++byte) {
                    if (((incoming[byte] ^ current[byte]) & (borrow_slots[byte] | borrow_slots[width + byte])) != 0) {
                        return invalid(index, end - 1, "Active owners or local borrows differ at a control-flow join");
                    }
                    uint8_t intersection = incoming[byte] & current[byte];
                    changed |= incoming[byte] != intersection;
                    incoming[byte] = intersection;
                }
            }
            if (changed && !next->queued) {
                if (pending_count >= count) {
                    return diagnostic(FPAS_INVALID_IMAGE, index, end - 1,
                                      "Verification block queue limit exhausted", "verification");
                }
                pending[pending_count++] = target;
                next->queued = true;
            }
        }
    }
    return diagnostic(FPAS_OK, FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, NULL, NULL);
}

static bool reserve(size_t *bytes, size_t count, size_t width)
{
    if (count > *bytes / width) {
        return false;
    }
    *bytes -= count * width;
    return true;
}

FpasDiagnostic fpas_verify_function(const FpasProgram *program, size_t index, size_t *work,
                                        const uint8_t *layouts)
{
    const FpasFunction *function = &program->functions[index];
    const FpasInstruction *instructions = program->instructions + function->first_instruction;
    const char *flag_error = fpas_function_flag_error(function->flags);
    if (flag_error != NULL) {
        return invalid(index, FPAS_NO_INSTRUCTION, flag_error);
    }
    if ((function->flags & FPAS_FUNCTION_RUNTIME) != 0) {
        const char *runtime_error = fpas_verify_runtime_routine(program, function);
        if (runtime_error != NULL) {
            return invalid(index, FPAS_NO_INSTRUCTION, runtime_error);
        }
    }
    size_t bytes = FPAS_METADATA_LIMIT - program->type_count;
    size_t length = function->instruction_count;
    FpasDiagnostic result = diagnostic(FPAS_INVALID_IMAGE, index, FPAS_NO_INSTRUCTION,
                                          "Could not allocate verifier state", "metadata");
    if (!reserve(&bytes, length, sizeof(uint32_t))) {
        return result;
    }
    uint32_t *map = calloc(length, sizeof(*map));
    if (map == NULL) {
        return result;
    }

    bool takes_fields = false;
    map[0] = 1;
    for (size_t pc = 0; pc < length; ++pc) {
        FpasInstruction instruction = instructions[pc];
        size_t fields = 0;
        if ((instruction.opcode == FPAS_OP_GET_FIELD || instruction.opcode == FPAS_OP_REPLACE_FIELD ||
             instruction.opcode == FPAS_OP_FIELD_PLACE || instruction.opcode == FPAS_OP_TAKE_FIELD) &&
            instruction.b < function->register_count) {
            FpasTypeId type = function->register_types[instruction.b];
            fields = fpas_variant_count(fpas_type_descriptor(program->types, program->type_count, type));
        }
        if (!charge(work, 1u + fields)) {
            free(map);
            return diagnostic(FPAS_INVALID_IMAGE, index, pc, "Verification work limit exhausted", "verification");
        }
        const char *error = fpas_verify_instruction(program, function, pc, instruction, layouts);
        if (error != NULL) {
            free(map);
            return invalid(index, pc, error);
        }
        if (!charge(work, window_size(program, instruction))) {
            free(map);
            return diagnostic(FPAS_INVALID_IMAGE, index, pc, "Verification work limit exhausted", "verification");
        }
        takes_fields |= instruction.opcode == FPAS_OP_TAKE_FIELD;
        if (ends_block(instruction.opcode) && pc + 1 < length) {
            map[pc + 1] = 1;
        }
        if (instruction.opcode == FPAS_OP_JUMP) {
            map[instruction.a] = 1;
        } else if (instruction.opcode == FPAS_OP_BRANCH) {
            map[instruction.b] = 1;
            map[instruction.c] = 1;
        }
    }

    size_t count = 0;
    for (size_t pc = 0; pc < length; ++pc) {
        count += map[pc] != 0;
    }
    size_t width = (function->register_count + 7u) / 8u;
    if (width == 0) {
        width = 1;
    }
    size_t owner_width = 0;
    if (function->register_roles != NULL) {
        for (uint32_t reg = 0; reg < function->register_count; ++reg) {
            if (fpas_register_role(function, reg) == FPAS_ROLE_OWNER) {
                owner_width = (size_t)function->register_count * 2 + 1;
                break;
            }
        }
    }
    size_t *field_offsets = NULL;
    if (takes_fields) {
        size_t entries = (size_t)function->register_count + 1;
        if (reserve(&bytes, entries, sizeof(*field_offsets))) {
            field_offsets = malloc(entries * sizeof(*field_offsets));
        }
        if (field_offsets == NULL ||
            !fpas_moved_field_layout(program, function, field_offsets, bytes / sizeof(uint32_t), work)) {
            bool exhausted = field_offsets != NULL && *work == 0;
            free(field_offsets);
            free(map);
            return exhausted ? diagnostic(FPAS_INVALID_IMAGE, index, FPAS_NO_INSTRUCTION,
                                          "Verification work limit exhausted", "verification") : result;
        }
        owner_width += field_offsets[entries - 1];
    }
    if (reserve(&bytes, count, sizeof(Block)) && reserve(&bytes, count, sizeof(uint32_t)) &&
        reserve(&bytes, count + 3, width) &&
        (owner_width == 0 || reserve(&bytes, count + 1, owner_width * sizeof(uint32_t)))) {
        Block *blocks = calloc(count, sizeof(*blocks));
        uint32_t *pending = malloc(count * sizeof(*pending));
        uint8_t *states = calloc(count + 3, width);
        uint32_t *ownership = owner_width == 0 ? NULL : calloc(count + 1, owner_width * sizeof(uint32_t));
        if (blocks != NULL && pending != NULL && states != NULL && (owner_width == 0 || ownership != NULL)) {
            uint32_t id = 0;
            for (uint32_t pc = 0; pc < length; ++pc) {
                if (map[pc] != 0) {
                    blocks[id].first = pc;
                    map[pc] = id++;
                }
            }
            result = verify_flow(program, index, map, blocks, count, states, states + count * width,
                                 pending, width, work, states + (count + 1) * width, ownership, owner_width, field_offsets);
        }
        free(ownership);
        free(states);
        free(pending);
        free(blocks);
    }
    free(field_offsets);
    free(map);
    return result;
}
