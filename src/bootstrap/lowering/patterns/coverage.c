/* [Documentation](../../../../docs/pascal/program-structure/build/bootstrap-source.md#pattern-matching) */

#include "lowering/patterns/pattern.h"

typedef struct {
    const Pattern **items;
    Id count;
} Row;

typedef VECTOR(Row) Matrix;

typedef struct {
    Compiler *c;
    Position pos;
    size_t *work;
} Coverage;

static bool any(const Pattern *pattern)
{
    return pattern->kind == MATCH_ANY || pattern->kind == MATCH_BIND;
}

static Row tail(Row row)
{
    return (Row){row.items + 1, row.count - 1};
}

static void charge(Coverage *check, size_t work)
{
    if (work > *check->work)
        fail(check->c, check->pos, "Case coverage is too complex");
    *check->work -= work;
}

static Row join(Coverage *check, const Pattern *fields, Id count, Row rest)
{
    charge(check, (size_t)count + rest.count);
    if (!count)
        return rest;
    const Pattern **items = allocate(check->c, (size_t)count + rest.count, sizeof(*items));
    for (Id i = 0; i < count; ++i)
        items[i] = &fields[i];
    for (Id i = 0; i < rest.count; ++i)
        items[count + i] = rest.items[i];
    return (Row){items, count + rest.count};
}

static bool covered(Coverage *check, Row query, Matrix rows, unsigned depth);

static bool contains(Compiler *c, const Pattern *pattern, FpasBits value)
{
    return pattern->kind == MATCH_RANGE &&
           pattern_order(c, pattern->type, pattern->as.range.low, value) <= 0 &&
           pattern_order(c, pattern->type, pattern->as.range.high, value) >= 0;
}

static bool scalar_column(Coverage *check, Row rest, Matrix rows, const FpasBits *point, unsigned depth)
{
    charge(check, rows.count);
    Matrix selected = {0};
    for (Id i = 0; i < rows.count; ++i) {
        Row row = rows.data[i];
        if (any(row.items[0]) || (point && contains(check->c, row.items[0], *point)))
            PUSH(check->c, selected, tail(row));
    }
    return covered(check, rest, selected, depth + 1);
}

static Pattern *wild_fields(Coverage *check, const Type *type, Id tag, Id *count)
{
    Field *fields = NULL;
    Id child = TY_VOID;
    if (type->kind == TY_ENUM) {
        *count = type->variants.data[tag].fields.count;
        fields = type->variants.data[tag].fields.data;
    } else {
        *count = type->kind == TY_OPTION && tag == 0 ? 0 : 1;
        child = type->kind == TY_RESULT && tag == 1 ? type->second : type->first;
    }
    charge(check, *count);
    Pattern *wild = *count ? allocate(check->c, *count, sizeof(*wild)) : NULL;
    for (Id i = 0; i < *count; ++i)
        wild[i] = (Pattern){.kind = MATCH_ANY, .type = fields ? fields[i].type : child};
    return wild;
}

static bool variant_column(Coverage *check, const Type *type, Id tag, const Pattern *fields,
                           Row rest, Matrix rows, unsigned depth)
{
    Id count;
    Pattern *wild = wild_fields(check, type, tag, &count);
    charge(check, rows.count);
    Matrix selected = {0};
    for (Id i = 0; i < rows.count; ++i) {
        Row row = rows.data[i];
        const Pattern *head = row.items[0];
        if (any(head))
            PUSH(check->c, selected, join(check, wild, count, tail(row)));
        else if (head->kind == MATCH_VARIANT && head->as.variant.tag == tag)
            PUSH(check->c, selected, join(check, head->as.variant.fields, count, tail(row)));
    }
    return covered(check, join(check, fields ? fields : wild, count, rest), selected, depth + 1);
}

static void next_boundary(Compiler *c, Id type, FpasBits current, FpasBits candidate,
                          FpasBits *next, bool *found)
{
    if (pattern_order(c, type, candidate, current) > 0 &&
        (!*found || pattern_order(c, type, candidate, *next) < 0)) {
        *next = candidate;
        *found = true;
    }
}

typedef struct {
    PatternRange range;
    FpasBits after;
    bool has_after;
} Interval;

static bool interval_covered(Coverage *check, Id type, PatternRange range,
                             Row rest, Matrix rows, unsigned depth)
{
    /* Between endpoint changes the same rows match every scalar in the interval. */
    charge(check, rows.count);
    VECTOR(Interval) changes = {0};
    for (Id i = 0; i < rows.count; ++i) {
        const Pattern *head = rows.data[i].items[0];
        if (head->kind != MATCH_RANGE || pattern_order(check->c, type, head->as.range.high, range.low) < 0 ||
            pattern_order(check->c, type, head->as.range.low, range.high) > 0)
            continue;
        Interval item = {.range = head->as.range};
        if (pattern_order(check->c, type, item.range.high, range.high) < 0)
            item.has_after = pattern_successor(check->c, type, item.range.high, &item.after);
        PUSH(check->c, changes, item);
    }
    FpasBits current = range.low;
    for (;;) {
        if (!scalar_column(check, rest, rows, &current, depth))
            return false;
        charge(check, changes.count);
        FpasBits next = {0};
        bool found = false;
        for (Id i = 0; i < changes.count; ++i) {
            Interval item = changes.data[i];
            next_boundary(check->c, type, current, item.range.low, &next, &found);
            if (item.has_after)
                next_boundary(check->c, type, current, item.after, &next, &found);
        }
        if (!found)
            return true;
        current = next;
    }
}

static bool enum_covered(Coverage *check, const Type *layout, const Pattern *head,
                         Row rest, Matrix rows, unsigned depth)
{
    charge(check, layout->variants.count);
    for (Id tag = 0; tag < layout->variants.count; ++tag) {
        FpasBits ordinal = {.low = (uint64_t)layout->variants.data[tag].ordinal};
        if ((any(head) || contains(check->c, head, ordinal)) &&
            !scalar_column(check, rest, rows, &ordinal, depth))
            return false;
    }
    return true;
}

static bool covered(Coverage *check, Row query, Matrix rows, unsigned depth)
{
    if (rows.count == 0)
        return false;
    if (query.count == 0)
        return true;
    if (depth > 512)
        fail(check->c, check->pos, "Case coverage is too deeply nested");

    const Pattern *head = query.items[0];
    Row rest = tail(query);
    Type *type = type_at(check->c, head->type);
    /* An unconditional column can prove coverage without expanding the remaining domain. */
    if (scalar_column(check, rest, rows, NULL, depth))
        return true;
    if (head->kind == MATCH_VARIANT)
        return variant_column(check, type, head->as.variant.tag, head->as.variant.fields, rest, rows, depth);
    if (pattern_ordinal_enum(type))
        return enum_covered(check, type, head, rest, rows, depth);
    if (head->kind == MATCH_RANGE)
        return interval_covered(check, head->type, head->as.range, rest, rows, depth);

    if (type && (type->kind == TY_ENUM || type->kind == TY_RESULT || type->kind == TY_OPTION)) {
        Id count = type->kind == TY_ENUM ? type->variants.count : 2;
        for (Id tag = 0; tag < count; ++tag)
            if (!variant_column(check, type, tag, NULL, rest, rows, depth))
                return false;
        return true;
    }
    PatternRange domain;
    if (!pattern_domain(check->c, head->type, &domain))
        return false;
    return interval_covered(check, head->type, domain, rest, rows, depth);
}

bool pattern_covered(Compiler *c, const Pattern *wanted, const PatternList *earlier, size_t *work)
{
    Coverage check = {.c = c, .pos = wanted->pos, .work = work};
    charge(&check, earlier->count);
    Matrix rows = {0};
    for (Id i = 0; i < earlier->count; ++i)
        PUSH(c, rows, ((Row){.items = earlier->data + i, .count = 1}));
    return covered(&check, (Row){.items = &wanted, .count = 1}, rows, 0);
}
