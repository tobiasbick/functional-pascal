/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#pattern-matching) */

#include "lowering/patterns/pattern.h"
#include "numeric/integer.h"

#include <string.h>

bool pattern_ordinal_enum(const Type *type)
{
    return type && type->kind == TY_ENUM && !type->error && !type->payload;
}

const FpasIntegerType *integer_storage(Id storage)
{
    return storage < FPAS_FIRST_DESCRIPTOR ? fpas_integer_type((uint8_t)storage) : NULL;
}

bool pattern_subject(Compiler *c, Id type)
{
    Type *layout = type_at(c, type);
    Id storage = storage_type(c, type);
    return storage == TY_BOOL || storage == TY_STRING || storage == TY_CHAR || integer_storage(storage) ||
           (layout && (layout->kind == TY_OPTION || layout->kind == TY_RESULT || layout->kind == TY_ENUM));
}

static Id scalar_storage(Compiler *c, Id type)
{
    return pattern_ordinal_enum(type_at(c, type)) ? TY_INT : storage_type(c, type);
}

int pattern_order(Compiler *c, Id type, FpasBits left, FpasBits right)
{
    Id storage = scalar_storage(c, type);
    if (storage == TY_STRING) {
        FpasString a = c->strings.data[(Id)left.low];
        FpasString b = c->strings.data[(Id)right.low];
        size_t length = a.length < b.length ? a.length : b.length;
        int order = memcmp(a.bytes, b.bytes, length);
        return order ? order : (a.length > b.length) - (a.length < b.length);
    }
    if (storage == TY_BOOL || storage == TY_CHAR)
        return (left.low > right.low) - (left.low < right.low);
    return fpas_integer_compare(integer_storage(storage), left, right);
}

bool pattern_successor(Compiler *c, Id type, FpasBits value, FpasBits *next)
{
    Id storage = scalar_storage(c, type);
    if (storage == TY_STRING) {
        FpasString text = c->strings.data[(Id)value.low];
        if (text.length == SIZE_MAX)
            return false;
        char *bytes = allocate(c, text.length + 1, 1);
        memcpy(bytes, text.bytes, text.length);
        *next = (FpasBits){.low = intern(c, bytes, text.length + 1)};
        return true;
    }
    if (storage == TY_BOOL) {
        *next = (FpasBits){.low = 1};
        return value.low == 0;
    }
    if (storage == TY_CHAR) {
        *next = (FpasBits){.low = value.low == 0xd7ff ? 0xe000 : value.low + 1};
        return value.low < 0x10ffff;
    }
    return fpas_integer_operation(FPAS_OP_ADD, integer_storage(storage), value,
                                  (FpasBits){.low = 1}, next) == FPAS_INTEGER_OK;
}

bool pattern_domain(Compiler *c, Id type, PatternRange *domain)
{
    Type *layout = type_at(c, type);
    if (layout && layout->kind == TY_SUBRANGE) {
        *domain = (PatternRange){.low.low = (uint64_t)layout->low, .high.low = (uint64_t)layout->high};
        return true;
    }
    Id storage = storage_type(c, type);
    if (storage == TY_BOOL) {
        *domain = (PatternRange){.high.low = 1};
        return true;
    }
    const FpasIntegerType *format = integer_storage(storage);
    if (!format)
        return false;
    unsigned highest = format->width - (format->is_signed ? 1u : 0u);
    FpasBits limit = {
        .low = highest >= 64 ? UINT64_MAX : (UINT64_C(1) << highest) - 1,
        .high = highest > 64 ? (highest == 128 ? UINT64_MAX : (UINT64_C(1) << (highest - 64)) - 1) : 0
    };
    FpasBits minimum = {0};
    if (format->is_signed) {
        FpasBits magnitude = {.low = highest < 64 ? UINT64_C(1) << highest : 0,
                              .high = highest >= 64 ? UINT64_C(1) << (highest - 64) : 0};
        if (!fpas_integer_from_magnitude(format, magnitude, true, &minimum))
            return false;
    }
    *domain = (PatternRange){minimum, limit};
    return true;
}
