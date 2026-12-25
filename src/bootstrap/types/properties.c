/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#type-properties) */

#include "compiler.h"

static bool owns(Compiler *c, Id type)
{
    Type *layout = type_at(c, type);
    if (!layout || layout->visit == c->type_walk)
        return false;
    layout->visit = c->type_walk;
    switch (layout->kind) {
    case TY_ARRAY: case TY_OPTION:
        return owns(c, layout->first);
    case TY_DICT:
        return owns(c, layout->second);
    case TY_RESULT:
        return owns(c, layout->first) || owns(c, layout->second);
    case TY_RECORD:
        if (layout->declaration && layout->declaration->release_routine)
            return true;
        for (Id i = 0; i < layout->fields.count; ++i)
            if (owns(c, layout->fields.data[i].type))
                return true;
        break;
    case TY_ENUM:
        for (Id i = 0; i < layout->variants.count; ++i) {
            const Variant *variant = &layout->variants.data[i];
            for (Id j = 0; j < variant->fields.count; ++j)
                if (owns(c, variant->fields.data[j].type))
                    return true;
        }
        break;
    }
    return false;
}

bool owned_type(Compiler *c, Id type)
{
    ++c->type_walk;
    return owns(c, type);
}

Id storage_type(Compiler *c, Id type)
{
    const Type *layout = type_at(c, type);
    if (layout && layout->kind == TY_SUBRANGE)
        return TY_INT;
    if (layout && layout->kind == TY_DISTINCT)
        return storage_type(c, layout->first);
    return type;
}

static bool prove_finite(Compiler *c, Id type);

static bool finite_layout(Compiler *c, const Type *layout)
{
    switch (layout->kind) {
    case TY_RECORD:
        for (Id i = 0; i < layout->fields.count; ++i)
            if (!prove_finite(c, layout->fields.data[i].type))
                return false;
        return true;
    case TY_ENUM:
        for (Id i = 0; i < layout->variants.count; ++i) {
            const Variant *variant = &layout->variants.data[i];
            Id j = 0;
            while (j < variant->fields.count && prove_finite(c, variant->fields.data[j].type))
                ++j;
            if (j == variant->fields.count)
                return true;
        }
        return false;
    case TY_RESULT:
        return prove_finite(c, layout->first) || prove_finite(c, layout->second);
    default:
        return true;
    }
}

static bool prove_finite(Compiler *c, Id type)
{
    Type *layout = type_at(c, type);
    if (!layout || layout->finite)
        return true;
    if (layout->checking_finite || layout->visit == c->type_walk)
        return false;
    layout->visit = c->type_walk;
    layout->checking_finite = true;
    layout->finite = finite_layout(c, layout);
    layout->checking_finite = false;
    /* A new base case can make a previously blocked cycle finite. */
    if (layout->finite)
        ++c->type_walk;
    return layout->finite;
}

bool finite_type(Compiler *c, Id type)
{
    ++c->type_walk;
    return prove_finite(c, type);
}
