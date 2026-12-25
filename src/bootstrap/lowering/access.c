/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

Id descriptor_kind(Generator *g, Id type)
{
    Type *t = type_at(g->c, type);
    return t ? t->kind : 0;
}

Id widen_subrange_type(Generator *g, Id type)
{
    return descriptor_kind(g, type) == TY_SUBRANGE ? TY_INT : type;
}

static Id locate_field(const Type *type, Id field)
{
    if (type && type->kind == TY_RECORD) {
        for (Id i = 0; i < type->fields.count; ++i)
            if (type->fields.data[i].name == field)
                return i;
    }
    return NONE;
}

bool in_record_unit(const Generator *g, const TypeDeclaration *record)
{
    return record && g->unit == record->unit;
}

static bool field_open(const Generator *g, const Type *type, Id index)
{
    return type->fields.data[index].visible || in_record_unit(g, type->declaration);
}

Id field_type(Generator *g, Id type, Id field)
{
    Type *record = type_at(g->c, type);
    Id index = locate_field(record, field);
    return index == NONE ? NONE : record->fields.data[index].type;
}

Id field_index(Generator *g, Id type, Id field, Position pos)
{
    Type *record = type_at(g->c, type);
    Id index = locate_field(record, field);
    if (index == NONE)
        fail(g->c, pos, "Unknown record field %s", spelling(g->c, field));
    if (!field_open(g, record, index))
        fail(g->c, pos, "Private field %s", spelling(g->c, field));
    return index;
}

Id indexed_type(Generator *g, Id type, Id *key, Position pos)
{
    Type *t = type_at(g->c, type);
    *key = TY_INT;
    if (type == TY_STRING)
        return TY_CHAR;
    if (t && t->kind == TY_ARRAY)
        return t->first;
    if (t && t->kind == TY_DICT) {
        *key = t->first;
        return t->second;
    }
    fail(g->c, pos, "Expected an array, dictionary or string");
}
