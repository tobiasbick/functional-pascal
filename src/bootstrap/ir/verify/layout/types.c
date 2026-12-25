/* [Documentation](../../../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#include "verify/layout/types.h"

#include <stdlib.h>

bool fpas_verify_value_type(const FpasProgram *program, FpasTypeId type)
{
    const FpasTypeDescriptor *descriptor = fpas_type_descriptor(program->types, program->type_count, type);
    FpasTypeId storage = fpas_storage_type(type, descriptor);
    return (storage >= FPAS_TYPE_BOOLEAN && storage <= FPAS_TYPE_STRING) || storage == FPAS_TYPE_ADDRESS ||
           storage == FPAS_TYPE_CHAR ||
           fpas_compound_type(descriptor) ||
           fpas_callable_type(descriptor) ||
           fpas_c_pointer_type(descriptor) ||
           fpas_host_resource(descriptor);
}

static bool valid_fields(const FpasProgram *program, const FpasField *fields, uint32_t count, size_t *field_budget)
{
    if (count > *field_budget || (count != 0 && fields == NULL)) {
        return false;
    }
    *field_budget -= count;
    for (uint32_t index = 0; index < count; ++index) {
        if (!fpas_verify_value_type(program, fields[index].type)) {
            return false;
        }
    }
    return true;
}

const char *fpas_verify_value_descriptor(const FpasProgram *program, const FpasTypeDescriptor *type,
                                            size_t *field_budget, size_t *variant_budget)
{
    switch (type->kind) {
    case FPAS_TYPE_KIND_OPAQUE:
        return type->as.opaque_name < program->string_count && program->strings[type->as.opaque_name].usable_name ?
               NULL : "Invalid opaque C type name";
    case FPAS_TYPE_KIND_C_POINTER: {
        const FpasTypeDescriptor *target = fpas_type_descriptor(program->types, program->type_count, type->as.element);
        return target != NULL &&
               (target->kind == FPAS_TYPE_KIND_OPAQUE || target->kind == FPAS_TYPE_KIND_CALLABLE) ?
               NULL : "Invalid C pointer target";
    }
    case FPAS_TYPE_KIND_HOST_RESOURCE:
        return type->as.resource.release_import < program->import_count ?
               NULL : "Host resource release import is out of range";
    case FPAS_TYPE_KIND_ARRAY:
    case FPAS_TYPE_KIND_OPTION:
        return fpas_verify_value_type(program, type->as.element) ? NULL : "Invalid element type";
    case FPAS_TYPE_KIND_DICTIONARY:
    case FPAS_TYPE_KIND_RESULT:
        return fpas_verify_value_type(program, type->as.pair.first) &&
               fpas_verify_value_type(program, type->as.pair.second) ? NULL : "Invalid element types";
    case FPAS_TYPE_KIND_DISTINCT:
        return type->as.distinct.base >= FPAS_TYPE_BOOLEAN && type->as.distinct.base <= FPAS_TYPE_STRING ?
               NULL : "Distinct base must be a primitive value type";
    case FPAS_TYPE_KIND_SUBRANGE:
        return type->as.subrange.low <= type->as.subrange.high ?
               NULL : "Subrange lower bound exceeds its upper bound";
    case FPAS_TYPE_KIND_RECORD:
        return valid_fields(program, type->as.record.fields, type->as.record.field_count, field_budget) ?
               NULL : "Invalid record fields";
    case FPAS_TYPE_KIND_ENUM:
        if (type->as.sum.count == 0 || type->as.sum.count > *variant_budget ||
            type->as.sum.flavor > 2 || type->as.sum.variants == NULL) {
            return "Invalid enum variants";
        }
        *variant_budget -= type->as.sum.count;
        for (uint32_t tag = 0; tag < type->as.sum.count; ++tag) {
            const FpasVariant *variant = &type->as.sum.variants[tag];
            if (variant->name >= program->string_count || !program->strings[variant->name].usable_name) {
                return "Invalid enum variant name";
            }
            if ((type->as.sum.flavor == 0 && variant->field_count != 0) ||
                !valid_fields(program, variant->fields, variant->field_count, field_budget)) {
                return "Invalid enum variant fields";
            }
        }
        return NULL;
    default:
        return "Unsupported type descriptor";
    }
}

/* Each record or variant needs all its stored fields to have a finite value.
   A single finite variant is enough for its containing type. */
enum { FINITE = 4 };

typedef struct {
    uint32_t parent;
    uint32_t missing;
} StoredLayout;

typedef struct {
    /* A parent type ID for one dependency, or type_count plus a shared layout index. */
    uint32_t target;
    uint32_t next;
} TypeLink;

typedef struct {
    uint32_t *heads;
    TypeLink *links;
    StoredLayout *layouts;
    size_t link_count, layout_count;
} LayoutGraph;

/* Count the graph first. On the second pass, link each child to the layouts that store it. */
static bool build_type_links(const FpasProgram *program, LayoutGraph *graph, uint8_t *marked, size_t budget)
{
    size_t links = 0, layouts = 0;
    for (uint32_t id = 0; id < program->type_count; ++id) {
        const FpasTypeDescriptor *type = &program->types[id];
        uint32_t count = fpas_stored_layout_count(type);
        if (!count || type->kind == FPAS_TYPE_KIND_ARRAY || type->kind == FPAS_TYPE_KIND_DICTIONARY) {
            marked[id] = FINITE;
        }
        for (uint32_t tag = 0; tag < count; ++tag) {
            size_t start = links;
            uint32_t slots = fpas_stored_slot_count(type, tag);
            for (uint32_t slot = 0; slot < slots; ++slot) {
                FpasTypeId child = fpas_slot_type(type, tag, slot);
                if (child < FPAS_FIRST_DESCRIPTOR) {
                    continue;
                }
                if (budget < sizeof(TypeLink)) {
                    return false;
                }
                budget -= sizeof(TypeLink);
                if (graph->heads) {
                    uint32_t index = child - FPAS_FIRST_DESCRIPTOR;
                    uint32_t target = (uint32_t)(program->type_count + layouts);
                    graph->links[links] = (TypeLink){target, graph->heads[index]};
                    graph->heads[index] = (uint32_t)links;
                }
                ++links;
            }
            if (links == start) {
                marked[id] = FINITE;
                continue;
            }
            if (links == start + 1) {
                if (graph->heads) {
                    graph->links[start].target = id;
                }
                continue;
            }
            if (budget < sizeof(StoredLayout)) {
                return false;
            }
            budget -= sizeof(StoredLayout);
            if (graph->heads) {
                graph->layouts[layouts] = (StoredLayout){id, (uint32_t)(links - start)};
            }
            ++layouts;
        }
    }
    graph->link_count = links;
    graph->layout_count = layouts;
    return true;
}

static size_t propagate_layout_flag(uint8_t *marked, size_t count, const LayoutGraph *graph,
                                    uint32_t *queue, uint8_t flag)
{
    size_t tail = 0;
    for (uint32_t id = 0; id < count; ++id) {
        if ((marked[id] & flag) != 0) {
            queue[tail++] = id;
        }
    }
    for (size_t head = 0; head < tail; ++head) {
        for (uint32_t edge = graph->heads[queue[head]]; edge != UINT32_MAX; edge = graph->links[edge].next) {
            uint32_t parent = graph->links[edge].target;
            if (parent >= count) {
                StoredLayout *layout = &graph->layouts[parent - count];
                if (flag == FINITE && --layout->missing != 0) {
                    continue;
                }
                parent = layout->parent;
            }
            if ((marked[parent] & flag) == 0) {
                marked[parent] |= flag;
                queue[tail++] = parent;
            }
        }
    }
    return tail;
}

static FpasCode mark_type_layouts(const FpasProgram *program, uint8_t *marked, size_t budget)
{
    size_t count = program->type_count;
    if (count > budget / (2 * sizeof(uint32_t))) {
        return FPAS_INVALID_IMAGE;
    }
    budget -= count * 2 * sizeof(uint32_t);
    LayoutGraph graph = {0};
    if (!build_type_links(program, &graph, marked, budget)) {
        return FPAS_INVALID_IMAGE;
    }
    graph.heads = malloc(count * sizeof(*graph.heads));
    uint32_t *queue = malloc(count * sizeof(*queue));
    if (graph.link_count) {
        graph.links = malloc(graph.link_count * sizeof(*graph.links));
    }
    if (graph.layout_count) {
        graph.layouts = malloc(graph.layout_count * sizeof(*graph.layouts));
    }
    FpasCode result = FPAS_INVALID_IMAGE;
    if (graph.heads && queue && (!graph.link_count || graph.links) && (!graph.layout_count || graph.layouts)) {
        for (size_t id = 0; id < count; ++id) {
            graph.heads[id] = UINT32_MAX;
        }
        if (build_type_links(program, &graph, marked, budget)) {
            result = propagate_layout_flag(marked, count, &graph, queue, FINITE) == count ?
                     FPAS_OK : FPAS_INVALID_PROGRAM;
        }
        if (result == FPAS_OK) {
            for (size_t id = 0; id < count; ++id) {
                const FpasTypeDescriptor *type = &program->types[id];
                marked[id] = fpas_callable_type(type) ? FPAS_LAYOUT_CALLABLE :
                             fpas_owned_record(type) || fpas_host_resource(type) ? FPAS_LAYOUT_OWNER : 0;
            }
            propagate_layout_flag(marked, count, &graph, queue, FPAS_LAYOUT_CALLABLE);
            propagate_layout_flag(marked, count, &graph, queue, FPAS_LAYOUT_OWNER);
        }
    }
    free(graph.layouts);
    free(graph.links);
    free(queue);
    free(graph.heads);
    return result;
}

static FpasDiagnostic invalid_layout(size_t function, const char *message)
{
    return (FpasDiagnostic){FPAS_INVALID_PROGRAM, function, FPAS_NO_INSTRUCTION, message, NULL};
}

static FpasDiagnostic check_layout_roles(const FpasProgram *program, const uint8_t *layouts)
{
    const FpasFunction *entry = &program->functions[program->entry];
    FpasTypeId result = program->types[entry->signature].as.callable.result_type;
    if (fpas_layout_flags(layouts, result) != 0) {
        return invalid_layout(program->entry, "The entry result must be a serializable value");
    }
    for (size_t index = 0; index < program->type_count; ++index) {
        const FpasTypeDescriptor *type = &program->types[index];
        if (type->kind == FPAS_TYPE_KIND_DICTIONARY && fpas_layout_flags(layouts, type->as.pair.first) != 0) {
            return invalid_layout(FPAS_NO_INDEX, "Dictionary keys cannot contain owners or callable values");
        }
        if (type->kind == FPAS_TYPE_KIND_CALLABLE) {
            const FpasSignature *signature = &type->as.callable;
            for (uint32_t param = 0; param < signature->parameter_count; ++param) {
                bool owns = fpas_layout_owns(layouts, signature->parameter_types[param]);
                if (owns != (fpas_parameter_mode(signature, param) >= FPAS_MODE_RESOURCE)) {
                    return invalid_layout(FPAS_NO_INDEX, "Parameter mode does not match the ownership layout");
                }
            }
        }
    }
    for (size_t index = 0; index < program->function_count; ++index) {
        const FpasFunction *function = &program->functions[index];
        for (uint32_t reg = 0; reg < function->register_count; ++reg) {
            FpasRegisterRole role = fpas_register_role(function, reg);
            bool owns = fpas_layout_owns(layouts, function->register_types[reg]);
            if (role != FPAS_ROLE_BORROW && owns != (role == FPAS_ROLE_OWNER)) {
                return invalid_layout(index, "Register role does not match the ownership layout");
            }
        }
    }
    for (size_t index = 0; index < program->global_count; ++index) {
        if (fpas_layout_owns(layouts, program->globals[index].type)) {
            return invalid_layout(FPAS_NO_INDEX, "Global slots require ordinary values");
        }
    }
    return (FpasDiagnostic){.function = FPAS_NO_INDEX, .instruction = FPAS_NO_INSTRUCTION};
}

FpasDiagnostic fpas_verify_type_layouts(const FpasProgram *program, uint8_t **out)
{
    size_t budget = FPAS_METADATA_LIMIT;
    size_t count = program->type_count;
    uint8_t *marked = count <= budget ? calloc(count, sizeof(*marked)) : NULL;
    FpasCode status = marked ? mark_type_layouts(program, marked, budget - count) : FPAS_INVALID_IMAGE;
    if (status != FPAS_OK) {
        free(marked);
        if (status == FPAS_INVALID_PROGRAM) {
            return invalid_layout(FPAS_NO_INDEX, "A recursive type has no finite value");
        }
        return (FpasDiagnostic){FPAS_INVALID_IMAGE, FPAS_NO_INDEX, FPAS_NO_INSTRUCTION,
                                  "Could not allocate type layout verifier state", "metadata"};
    }
    FpasDiagnostic result = check_layout_roles(program, marked);
    if (result.code != FPAS_OK) {
        free(marked);
        return result;
    }
    *out = marked;
    return result;
}
