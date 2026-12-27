/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/graph/graphs.h"
#include "host/catalog.h"
#include "verify/layout/types.h"

#include <stdlib.h>

typedef enum {
    EFFECT_FORBIDDEN = 1,
    CLOSURE_TARGET = 2,
    EFFECT_UNRESOLVED = 4
} Effect;

typedef struct {
    uint32_t dependent;
    uint32_t next;
} EffectLink;

typedef struct {
    uint32_t *heads;
    uint8_t *effects;
    EffectLink *links;
    size_t capacity;
    size_t count;
    size_t *work;
    bool work_exhausted;
} Effects;

static bool charge(size_t *work, size_t amount)
{
    if (amount > *work) {
        return false;
    }
    *work -= amount;
    return true;
}

static bool charge_effects(Effects *effects, size_t amount)
{
    if (!charge(effects->work, amount)) {
        effects->work_exhausted = true;
        return false;
    }
    return true;
}

static bool link_effect(Effects *effects, uint32_t dependent, uint32_t dependency)
{
    if (effects->count == effects->capacity) {
        return false;
    }
    if (effects->heads != NULL) {
        effects->links[effects->count] = (EffectLink){dependent, effects->heads[dependency]};
        effects->heads[dependency] = (uint32_t)effects->count;
    }
    ++effects->count;
    return true;
}

static void mark(Effects *effects, uint32_t vertex, Effect effect)
{
    if (effects->effects != NULL) {
        effects->effects[vertex] |= (uint8_t)effect;
    }
}

static bool link_instructions(Effects *effects, const FpasProgram *program, uint32_t id)
{
    const FpasFunction *function = &program->functions[id];
    uint32_t function_count = (uint32_t)program->function_count;
    if (!charge_effects(effects, (size_t)function->register_count + function->instruction_count)) {
        return false;
    }
    for (uint32_t reg = 0; reg < function->register_count; ++reg) {
        if (fpas_register_role(function, reg) == FPAS_ROLE_OWNER &&
            !link_effect(effects, id, function_count + (function->register_types[reg] - FPAS_FIRST_DESCRIPTOR))) {
            return false;
        }
    }
    for (uint32_t pc = 0; pc < function->instruction_count; ++pc) {
        FpasInstruction instruction = program->instructions[function->first_instruction + pc];
        switch (instruction.opcode) {
        case FPAS_OP_CALL:
            if (!link_effect(effects, id, instruction.b)) {
                return false;
            }
            break;
        case FPAS_OP_CALL_VALUE: {
            uint32_t signature = function->register_types[instruction.b] - FPAS_FIRST_DESCRIPTOR;
            if (!link_effect(effects, id, function_count + signature)) {
                return false;
            }
            break;
        }
        case FPAS_OP_MAKE_CLOSURE: {
            uint32_t signature = function_count + program->functions[instruction.b].signature;
            mark(effects, signature, CLOSURE_TARGET);
            if (!link_effect(effects, signature, instruction.b)) {
                return false;
            }
            break;
        }
        case FPAS_OP_GLOBAL_GET:
            if (program->globals[instruction.b].mutable) {
                mark(effects, id, EFFECT_FORBIDDEN);
            }
            break;
        case FPAS_OP_CALL_C:
            if (!program->c_imports[instruction.b].worker_math)
                mark(effects, id, EFFECT_FORBIDDEN);
            break;
        case FPAS_OP_GLOBAL_SET:
        case FPAS_OP_GLOBAL_PLACE:
        case FPAS_OP_SET_EXIT_CODE:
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
            mark(effects, id, EFFECT_FORBIDDEN);
            break;
        case FPAS_OP_HOST_CALL:
            if (!fpas_host_parallel_read(fpas_host_import_operation(program, instruction.b))) {
                mark(effects, id, EFFECT_FORBIDDEN);
            }
            break;
        default:
            break;
        }
    }
    return true;
}

static bool link_cleanup(Effects *effects, const FpasProgram *program, const uint8_t *layouts, uint32_t index)
{
    if ((layouts[index] & FPAS_LAYOUT_OWNER) == 0) {
        return true;
    }
    uint32_t function_count = (uint32_t)program->function_count;
    uint32_t vertex = function_count + index;
    const FpasTypeDescriptor *type = &program->types[index];
    if (fpas_host_resource(type)) {
        mark(effects, vertex, EFFECT_FORBIDDEN);
        return true;
    }
    if (fpas_owned_record(type) && !link_effect(effects, vertex, type->as.record.release_index - 1)) {
        return false;
    }
    uint32_t tags = fpas_stored_layout_count(type);
    if (!charge_effects(effects, tags)) {
        return false;
    }
    for (uint32_t tag = 0; tag < tags; ++tag) {
        uint32_t slots = fpas_stored_slot_count(type, tag);
        if (!charge_effects(effects, slots)) {
            return false;
        }
        for (uint32_t slot = 0; slot < slots; ++slot) {
            FpasTypeId child = fpas_slot_type(type, tag, slot);
            if (fpas_layout_owns(layouts, child) &&
                !link_effect(effects, vertex, function_count + (child - FPAS_FIRST_DESCRIPTOR))) {
                return false;
            }
        }
    }
    return true;
}

static bool link_program(Effects *effects, const FpasProgram *program, const uint8_t *layouts)
{
    for (uint32_t id = 0; id < program->function_count; ++id) {
        if (!link_instructions(effects, program, id)) {
            return false;
        }
    }
    for (uint32_t index = 0; index < program->type_count; ++index) {
        if (!link_cleanup(effects, program, layouts, index)) {
            return false;
        }
    }
    return true;
}

/* Each effect reaches a fixed point by visiting each newly marked vertex once. */
static void propagate(Effects *effects, uint32_t *queue, uint32_t vertices, uint8_t flag)
{
    size_t tail = 0;
    for (uint32_t index = 0; index < vertices; ++index) {
        if ((effects->effects[index] & flag) != 0) {
            queue[tail++] = index;
        }
    }
    for (size_t head = 0; head < tail; ++head) {
        for (uint32_t edge = effects->heads[queue[head]]; edge != FPAS_NONE; edge = effects->links[edge].next) {
            uint32_t dependent = effects->links[edge].dependent;
            if ((effects->effects[dependent] & flag) == 0) {
                effects->effects[dependent] |= flag;
                queue[tail++] = dependent;
            }
        }
    }
}

static FpasDiagnostic verify_nodes(const FpasProgram *program, const uint8_t *effects)
{
    /* Every graph is checked, including those invoked by RUN_GRAPH within a node. */
    for (size_t index = 0; index < program->graph_count; ++index) {
        const FpasGraph *graph = &program->graphs[index];
        for (uint32_t node = 0; node < graph->node_count; ++node) {
            uint32_t function = graph->nodes[node].function;
            uint8_t effect = effects[function];
            if ((effect & EFFECT_UNRESOLVED) != 0) {
                return (FpasDiagnostic){FPAS_INVALID_PROGRAM, function, FPAS_NO_INSTRUCTION,
                    "unresolved indirect call", NULL};
            }
            if ((effect & EFFECT_FORBIDDEN) != 0) {
                return (FpasDiagnostic){FPAS_INVALID_PROGRAM, function, FPAS_NO_INSTRUCTION,
                    "Parallel graph node may access shared mutable state, perform a forbidden host operation or call an unresolved closure", NULL};
            }
        }
    }
    return (FpasDiagnostic){.function = FPAS_NO_INDEX, .instruction = FPAS_NO_INSTRUCTION};
}

FpasDiagnostic fpas_verify_graph_effects(const FpasProgram *program, const uint8_t *layouts, size_t *work,
                                         const bool *unresolved)
{
    uint32_t vertices = (uint32_t)(program->function_count + program->type_count);
    if (vertices == 0) {
        return (FpasDiagnostic){.function = FPAS_NO_INDEX, .instruction = FPAS_NO_INSTRUCTION};
    }
    size_t size = sizeof(uint32_t) * 2 + sizeof(uint8_t);
    size_t budget = FPAS_METADATA_LIMIT - program->type_count;
    FpasDiagnostic result = {FPAS_INVALID_IMAGE, FPAS_NO_INDEX, FPAS_NO_INSTRUCTION,
                               "Could not allocate graph effect verifier state", "metadata"};
    if (vertices > budget / size) {
        return result;
    }
    if (!charge(work, (size_t)vertices * 3)) {
        result.message = "Graph effect verification work limit exhausted";
        result.limit = "verification";
        return result;
    }
    Effects effects = {.capacity = (budget - (size_t)vertices * size) / sizeof(EffectLink), .work = work};
    if (!link_program(&effects, program, layouts)) {
        if (effects.work_exhausted) {
            result.message = "Graph effect verification work limit exhausted";
            result.limit = "verification";
        }
        return result;
    }
    if (!charge(work, effects.count)) {
        result.message = "Graph effect verification work limit exhausted";
        result.limit = "verification";
        return result;
    }
    effects.capacity = effects.count;
    effects.count = 0;
    effects.heads = malloc((size_t)vertices * sizeof(*effects.heads));
    effects.effects = calloc(vertices, sizeof(*effects.effects));
    effects.links = effects.capacity == 0 ? NULL : malloc(effects.capacity * sizeof(*effects.links));
    uint32_t *queue = malloc((size_t)vertices * sizeof(*queue));
    if (effects.heads != NULL && effects.effects != NULL && queue != NULL &&
        (effects.capacity == 0 || effects.links != NULL)) {
        for (uint32_t index = 0; index < vertices; ++index) {
            effects.heads[index] = FPAS_NONE;
        }
        if (link_program(&effects, program, layouts)) {
            if (unresolved != NULL) {
                for (uint32_t index = 0; index < program->function_count; ++index) {
                    if (unresolved[index]) {
                        mark(&effects, index, EFFECT_UNRESOLVED);
                    }
                }
                propagate(&effects, queue, vertices, EFFECT_UNRESOLVED);
            }
            for (uint32_t index = 0; index < program->type_count; ++index) {
                uint32_t vertex = (uint32_t)program->function_count + index;
                if (fpas_callable_type(&program->types[index]) && (effects.effects[vertex] & CLOSURE_TARGET) == 0) {
                    mark(&effects, vertex, EFFECT_FORBIDDEN);
                }
            }
            propagate(&effects, queue, vertices, EFFECT_FORBIDDEN);
            result = verify_nodes(program, effects.effects);
        } else {
            result.message = "Graph effect verification work limit exhausted";
            result.limit = "verification";
        }
    }
    free(queue);
    free(effects.links);
    free(effects.effects);
    free(effects.heads);
    return result;
}
