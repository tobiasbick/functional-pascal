/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/places.h"
#include "verify/layout/types.h"
#include "verify/instructions/collections.h"

static bool is_path(FpasRegisterRole role)
{
    return role == FPAS_ROLE_PLACE || role == FPAS_ROLE_BORROW;
}

const char *fpas_verify_place(const FpasProgram *program, const FpasFunction *function,
                                FpasInstruction instruction, const uint8_t *layouts)
{
    uint32_t a = instruction.a;
    uint32_t b = instruction.b;
    uint32_t c = instruction.c;
    const FpasTypeId *types = function->register_types;
    FpasRegisterRole destination = fpas_register_role(function, a);
    switch (instruction.opcode) {
    case FPAS_OP_GLOBAL_PLACE:
        return destination == FPAS_ROLE_PLACE && b < program->global_count &&
               program->globals[b].mutable && types[a] == program->globals[b].type ?
               NULL : "GLOBAL_PLACE requires a mutable global and a matching place register";
    case FPAS_OP_END_BORROW: {
        uint32_t inputs = function->capture_count + program->types[function->signature].as.callable.parameter_count;
        return destination == FPAS_ROLE_BORROW && a >= inputs ? NULL : "END_BORROW requires a local borrow";
    }
    default: break;
    }
    if (fpas_layout_owns(layouts, types[b])) {
        return "Exclusive places and borrows require ordinary values";
    }
    FpasRegisterRole source = fpas_register_role(function, b);
    switch (instruction.opcode) {
    case FPAS_OP_LOCAL_PLACE:
        return destination == FPAS_ROLE_PLACE && source == FPAS_ROLE_VALUE && types[a] == types[b] ?
               NULL : "LOCAL_PLACE requires a value register and a matching place register";
    case FPAS_OP_FIELD_PLACE: {
        const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count, types[b]);
        return destination == FPAS_ROLE_PLACE && is_path(source) && fpas_verify_field(type, c, types[a]) ?
               NULL : "FIELD_PLACE requires a path and a matching field place";
    }
    case FPAS_OP_INDEX_PLACE: {
        const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count, types[b]);
        if (destination != FPAS_ROLE_PLACE || !is_path(source) ||
            fpas_register_role(function, c) != FPAS_ROLE_VALUE || type == NULL) {
            return "INDEX_PLACE requires a path, index value and element place";
        }
        bool array = type->kind == FPAS_TYPE_KIND_ARRAY && types[c] == FPAS_TYPE_INT64 && types[a] == type->as.element;
        bool dictionary = type->kind == FPAS_TYPE_KIND_DICTIONARY && types[c] == type->as.pair.first &&
                          types[a] == type->as.pair.second;
        return array || dictionary ? NULL : "INDEX_PLACE index or destination type does not match the container";
    }
    case FPAS_OP_BORROW:
        return destination == FPAS_ROLE_BORROW && is_path(source) && types[a] == types[b] && c == FPAS_MODE_VAR ?
               NULL : "BORROW requires an exclusive borrow register and matching path";
    case FPAS_OP_LOAD_BORROW:
        return destination == FPAS_ROLE_VALUE && source == FPAS_ROLE_BORROW && types[a] == types[b] ?
               NULL : "LOAD_BORROW requires matching borrow and value types";
    case FPAS_OP_STORE_BORROW:
        return destination == FPAS_ROLE_BORROW && source == FPAS_ROLE_VALUE && types[a] == types[b] ?
               NULL : "STORE_BORROW requires matching borrow and value types";
    default:
        return "Unknown place instruction";
    }
}

static uint32_t find_definition(const FpasInstruction *code, uint32_t first, uint32_t before,
                                uint32_t reg, size_t *work)
{
    while (before > first && *work != 0) {
        --*work;
        uint32_t pc = --before;
        FpasRegisterAccess access = fpas_register_access(code[pc]);
        if (access.write == reg) {
            return pc;
        }
        if (access.clear == reg) {
            break;
        }
    }
    return FPAS_NONE;
}

typedef struct {
    uint32_t definition, root, depth;
    uint16_t kind;
} PlaceOrigin;

static PlaceOrigin find_origin(const FpasInstruction *code, uint32_t inputs, uint32_t first,
                               uint32_t pc, size_t *work)
{
    PlaceOrigin origin = {.definition = FPAS_NONE, .root = FPAS_NONE};
    uint32_t reg = code[pc].b;
    while (reg >= inputs) {
        pc = find_definition(code, first, pc, reg, work);
        if (pc == FPAS_NONE)
            return origin;
        if (!origin.depth)
            origin.definition = pc;
        FpasInstruction instruction = code[pc];
        if (instruction.opcode == FPAS_OP_LOCAL_PLACE || instruction.opcode == FPAS_OP_GLOBAL_PLACE) {
            origin.kind = instruction.opcode;
            origin.root = instruction.b;
            return origin;
        }
        if (instruction.opcode != FPAS_OP_FIELD_PLACE && instruction.opcode != FPAS_OP_INDEX_PLACE)
            return origin;
        ++origin.depth;
        reg = instruction.b;
    }
    /* A forwarded var parameter already denotes a path on entry. */
    origin.kind = FPAS_OP_BORROW;
    origin.root = reg;
    return origin;
}

static bool same_prefix(const FpasInstruction *code, uint32_t first, uint32_t left, uint32_t right,
                         uint32_t left_depth, uint32_t right_depth, size_t *work)
{
    if (left_depth == 0 || right_depth == 0)
        return true;
    while (left_depth > right_depth && left != FPAS_NONE) {
        left = find_definition(code, first, left, code[left].b, work);
        --left_depth;
    }
    while (right_depth > left_depth && right != FPAS_NONE) {
        right = find_definition(code, first, right, code[right].b, work);
        --right_depth;
    }
    while (left != FPAS_NONE && right != FPAS_NONE) {
        if (left == right) {
            return true;
        }
        if (code[left].opcode != FPAS_OP_FIELD_PLACE || code[right].opcode != FPAS_OP_FIELD_PLACE ||
            code[left].c != code[right].c) {
            return false;
        }
        if (--left_depth == 0)
            return true;
        left = find_definition(code, first, left, code[left].b, work);
        right = find_definition(code, first, right, code[right].b, work);
    }
    return false;
}

bool fpas_provable_overlap(const FpasInstruction *code, uint32_t inputs,
                           uint32_t first, uint32_t pc, const uint8_t *state,
                           uint32_t *first_borrow, size_t *work)
{
    PlaceOrigin origin = {0};
    /* A finished borrow cannot become active again in this block visit.
       Place definitions can still precede the earliest live borrow. */
    uint32_t start = *first_borrow;
    *first_borrow = pc;
    for (uint32_t earlier = pc; earlier > start && *work != 0;) {
        --*work;
        FpasInstruction previous = code[--earlier];
        if (previous.opcode != FPAS_OP_BORROW || previous.c != FPAS_MODE_VAR ||
            (state[previous.a / 8] & (1u << (previous.a % 8))) == 0 ||
            find_definition(code, first, pc, previous.a, work) != earlier) {
            continue;
        }

        if (*first_borrow == pc) {
            origin = find_origin(code, inputs, first, pc, work);
        }
        *first_borrow = earlier;
        PlaceOrigin other = find_origin(code, inputs, first, earlier, work);
        if (*work != 0 && code[pc].b == previous.b && origin.definition == other.definition) {
            return true;
        }

        if (origin.root != FPAS_NONE && origin.root == other.root && origin.kind == other.kind &&
            same_prefix(code, first, origin.definition, other.definition, origin.depth, other.depth, work)) {
            return true;
        }
    }
    return false;
}
