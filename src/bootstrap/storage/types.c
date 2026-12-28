/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "compiler.h"
#include <stdlib.h>

Type *type_at(const Compiler *c, Id id)
{
    if (symbolic_type(id)) {
        Id index = id & (UINT32_MAX >> 1);
        return index < c->symbolic_types.count ? c->symbolic_types.data[index] : NULL;
    }
    return id >= FPAS_FIRST_DESCRIPTOR && id - FPAS_FIRST_DESCRIPTOR < c->types.count
         ? c->types.data[id - FPAS_FIRST_DESCRIPTOR] : NULL;
}

Id add_type(Compiler *c, Type *type)
{
    if (c->types.count >= (UINT32_C(1) << 31) - FPAS_FIRST_DESCRIPTOR)
        fail(c, (Position){0}, "Too many concrete types");
    Id id = c->types.count + FPAS_FIRST_DESCRIPTOR;
    PUSH(c, c->types, type);
    return id;
}

bool symbolic_type(Id id)
{
    return id != NONE && (id & (UINT32_C(1) << 31)) != 0;
}

Id add_symbolic_type(Compiler *c, Type *type)
{
    if (c->symbolic_types.count == (UINT32_MAX >> 1))
        fail(c, (Position){0}, "Too many symbolic types");
    Id id = c->symbolic_types.count | (UINT32_C(1) << 31);
    PUSH(c, c->symbolic_types, type);
    return id;
}

Id canonical_type(const Compiler *c, Id id)
{
    const Type *type = type_at(c, id);
    return type && type->canonical ? type->canonical : id;
}

static uint32_t layout_hash(const Compiler *c, const Type *type)
{
    if (type->kind == TY_CALL) {
        uint32_t hash = canonical_type(c, type->first);
        for (Id i = 0; i < type->fields.count; ++i)
            hash = hash * 31 + canonical_type(c, type->fields.data[i].type);
        return hash;
    }
    return (type->kind * 31 + canonical_type(c, type->first)) * 31 + canonical_type(c, type->second);
}

static void grow_type_buckets(Compiler *c)
{
    if (c->type_bucket_cap > SIZE_MAX / 2)
        fail(c, (Position){0}, "Compiler storage size overflow");
    size_t next_cap = c->type_bucket_cap ? c->type_bucket_cap * 2 : 4096;
    if (next_cap > SIZE_MAX / sizeof(*c->type_buckets))
        fail(c, (Position){0}, "Compiler storage size overflow");
    Id *buckets = calloc(next_cap, sizeof(*buckets));
    if (!buckets)
        fail(c, (Position){0}, "Out of memory");
    size_t mask = next_cap - 1;
    for (size_t i = 0; i < c->type_bucket_cap; ++i) {
        for (Id id = c->type_buckets[i], next; id; id = next) {
            Type *type = type_at(c, id);
            next = type->next_interned;
            Id *slot = &buckets[layout_hash(c, type) & mask];
            type->next_interned = *slot;
            *slot = id;
        }
    }
    free(c->type_buckets);
    c->type_buckets = buckets;
    c->type_bucket_cap = next_cap;
}

/* Hash runtime layouts so signatures that differ only in labels share a bucket. */
static Id *layout_bucket(Compiler *c, uint32_t hash)
{
    if (!c->type_buckets)
        grow_type_buckets(c);
    return &c->type_buckets[hash & (c->type_bucket_cap - 1)];
}

static Id insert_layout(Compiler *c, Type *type, bool abstract, Id *bucket)
{
    type->next_interned = *bucket;
    *bucket = abstract ? add_symbolic_type(c, type) : add_type(c, type);
    Id inserted = *bucket;
    if (((size_t)c->types.count + (size_t)c->symbolic_types.count) * 2 >= c->type_bucket_cap)
        grow_type_buckets(c);
    return inserted;
}

Id compound(Compiler *c, Id kind, Id first, Id second)
{
    bool abstract = symbolic_type(first) || symbolic_type(second);
    Id canonical = 0;
    Id first_layout = canonical_type(c, first), second_layout = canonical_type(c, second);
    Id *bucket = layout_bucket(c, (kind * 31 + first_layout) * 31 + second_layout);
    for (Id id = *bucket, next; id; id = next) {
        const Type *type = type_at(c, id);
        next = type->next_interned;
        if (type->kind != kind || symbolic_type(id) != abstract)
            continue;
        if (type->first == first && type->second == second)
            return id;
        if (!type->canonical && canonical_type(c, type->first) == first_layout &&
            canonical_type(c, type->second) == second_layout)
            canonical = id;
    }
    Type *type = allocate(c, 1, sizeof(*type));
    type->kind = kind;
    type->first = first;
    type->second = second;
    type->canonical = canonical;
    return insert_layout(c, type, abstract, bucket);
}

Id signature(Compiler *c, const Function *fn)
{
    bool abstract = symbolic_type(fn->result);
    Id returned = canonical_type(c, fn->result);
    uint32_t hash = returned;
    for (Id i = 0; i < fn->parameters.count; ++i) {
        Id parameter = fn->parameters.data[i].type;
        abstract |= symbolic_type(parameter);
        hash = hash * 31 + canonical_type(c, parameter);
    }
    Id canonical = 0;
    Id *bucket = layout_bucket(c, hash);
    for (Id id = *bucket, next; id; id = next) {
        const Type *type = type_at(c, id);
        next = type->next_interned;
        if (type->kind != TY_CALL || symbolic_type(id) != abstract ||
            type->fields.count != fn->parameters.count || canonical_type(c, type->first) != returned)
            continue;
        bool same_labels = (type->first == fn->result) && (type->pure == fn->pure);
        Id k = 0;
        for (; k < type->fields.count; ++k) {
            Field left = type->fields.data[k], right = fn->parameters.data[k];
            if (left.borrow != right.borrow || left.resource != right.resource ||
                canonical_type(c, left.type) != canonical_type(c, right.type))
                break;
            same_labels &= left.type == right.type && left.name == right.name;
        }
        if (k != type->fields.count)
            continue;
        if (same_labels)
            return id;
        if (!type->canonical)
            canonical = id;
    }
    Type *type = allocate(c, 1, sizeof(*type));
    type->kind = TY_CALL;
    type->first = fn->result;
    type->pure = fn->pure;
    type->canonical = canonical;
    for (Id i = 0; i < fn->parameters.count; ++i)
        PUSH(c, type->fields, fn->parameters.data[i]);
    return insert_layout(c, type, abstract, bucket);
}
