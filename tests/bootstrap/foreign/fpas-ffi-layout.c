/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

/*
 * Layout test library for Std.Interop.C. It reports the C compiler's sizeof, alignof, and
 * offsetof for each test struct, writes through pointers, and checks values that FPAS writes.
 */

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

/* Padding between members of different sizes. */
typedef struct ffi_layout_padding {
    uint8_t small;
    int32_t word;
    uint16_t half;
    double real;
    _Bool flag;
} ffi_layout_padding;

/* A struct that contains another struct. */
typedef struct ffi_layout_nested {
    uint8_t tag;
    ffi_layout_padding inner;
    int16_t tail;
} ffi_layout_nested;

/* Fixed arrays, including a two-dimensional array. */
typedef struct ffi_layout_arrays {
    uint8_t bytes[3];
    int32_t words[2];
    uint8_t grid[2][3];
    float ratio;
} ffi_layout_arrays;

#pragma pack(push, 1)
/* A struct with a member alignment of at most one. */
typedef struct ffi_layout_packed {
    uint8_t small;
    uint32_t word;
    uint16_t half;
} ffi_layout_packed;
#pragma pack(pop)

/* Align word at the start of the payload so C computes the gap after small. */
typedef struct ffi_layout_payload {
    _Alignas(16) uint32_t word;
    uint8_t last;
} ffi_layout_payload;

typedef struct ffi_layout_aligned {
    uint8_t small;
    ffi_layout_payload payload;
} ffi_layout_aligned;

/* A struct whose alignment is raised to 32 through its first member. */
typedef struct ffi_layout_wide {
    _Alignas(32) uint8_t small;
    uint16_t half;
} ffi_layout_wide;

/* Target-dependent C types. */
typedef struct ffi_layout_target {
    char c;
    long l;
    unsigned long ul;
    size_t size;
    ptrdiff_t diff;
    wchar_t wide;
} ffi_layout_target;

/* Pointer members. */
typedef struct ffi_layout_pointers {
    const uint8_t *data;
    ffi_layout_padding *item;
    void *opaque;
    int32_t count;
} ffi_layout_pointers;

/* A C enum with gaps between its values. */
enum ffi_layout_color { FFI_RED = 0, FFI_GREEN = 2, FFI_BLUE = 7 };

/* Return sizeof of struct Which, or -1 for an unknown struct. */
EXPORT int64_t ffi_layout_size(int32_t which)
{
    switch (which) {
    case 0: return (int64_t)sizeof(ffi_layout_padding);
    case 1: return (int64_t)sizeof(ffi_layout_nested);
    case 2: return (int64_t)sizeof(ffi_layout_arrays);
    case 3: return (int64_t)sizeof(ffi_layout_packed);
    case 4: return (int64_t)sizeof(ffi_layout_aligned);
    case 5: return (int64_t)sizeof(ffi_layout_wide);
    case 6: return (int64_t)sizeof(ffi_layout_target);
    case 7: return (int64_t)sizeof(ffi_layout_pointers);
    case 8: return (int64_t)sizeof(enum ffi_layout_color);
    default: return -1;
    }
}

/* Return alignof of struct Which, or -1 for an unknown struct. */
EXPORT int64_t ffi_layout_align(int32_t which)
{
    switch (which) {
    case 0: return (int64_t)_Alignof(ffi_layout_padding);
    case 1: return (int64_t)_Alignof(ffi_layout_nested);
    case 2: return (int64_t)_Alignof(ffi_layout_arrays);
    case 3: return (int64_t)_Alignof(ffi_layout_packed);
    case 4: return (int64_t)_Alignof(ffi_layout_aligned);
    case 5: return (int64_t)_Alignof(ffi_layout_wide);
    case 6: return (int64_t)_Alignof(ffi_layout_target);
    case 7: return (int64_t)_Alignof(ffi_layout_pointers);
    case 8: return (int64_t)_Alignof(enum ffi_layout_color);
    default: return -1;
    }
}

#define FIELD(type, member) ((int64_t)offsetof(type, member))

/* Return offsetof of member Field of struct Which, or -1 for an unknown member. */
EXPORT int64_t ffi_layout_offset(int32_t which, int32_t field)
{
    static const int64_t padding[] = {
        FIELD(ffi_layout_padding, small), FIELD(ffi_layout_padding, word),
        FIELD(ffi_layout_padding, half), FIELD(ffi_layout_padding, real),
        FIELD(ffi_layout_padding, flag)};
    static const int64_t nested[] = {
        FIELD(ffi_layout_nested, tag), FIELD(ffi_layout_nested, inner),
        FIELD(ffi_layout_nested, tail)};
    static const int64_t arrays[] = {
        FIELD(ffi_layout_arrays, bytes), FIELD(ffi_layout_arrays, words),
        FIELD(ffi_layout_arrays, grid), FIELD(ffi_layout_arrays, ratio)};
    static const int64_t packed[] = {
        FIELD(ffi_layout_packed, small), FIELD(ffi_layout_packed, word),
        FIELD(ffi_layout_packed, half)};
    static const int64_t aligned[] = {
        FIELD(ffi_layout_aligned, small), FIELD(ffi_layout_aligned, payload.word),
        FIELD(ffi_layout_aligned, payload.last)};
    static const int64_t wide[] = {FIELD(ffi_layout_wide, small), FIELD(ffi_layout_wide, half)};
    static const int64_t target[] = {
        FIELD(ffi_layout_target, c), FIELD(ffi_layout_target, l), FIELD(ffi_layout_target, ul),
        FIELD(ffi_layout_target, size), FIELD(ffi_layout_target, diff),
        FIELD(ffi_layout_target, wide)};
    static const int64_t pointers[] = {
        FIELD(ffi_layout_pointers, data), FIELD(ffi_layout_pointers, item),
        FIELD(ffi_layout_pointers, opaque), FIELD(ffi_layout_pointers, count)};
    static const int64_t *const tables[] = {padding, nested, arrays, packed, aligned, wide, target,
                                            pointers};
    static const int32_t counts[] = {5, 3, 4, 3, 3, 2, 6, 4};
    if (which < 0 || which >= 8 || field < 0 || field >= counts[which]) {
        return -1;
    }
    return tables[which][field];
}

/* Fill Item with the values that the FPAS test expects. */
EXPORT void ffi_layout_fill_padding(ffi_layout_padding *item)
{
    item->small = 200;
    item->word = -123456;
    item->half = 65000;
    item->real = 2.5;
    item->flag = 1;
}

/* Return 1 when Item holds the values that the FPAS test writes. */
EXPORT int32_t ffi_layout_check_padding(const ffi_layout_padding *item)
{
    return item->small == 17 && item->word == 70000 && item->half == 3 && item->real == -0.75 &&
           item->flag == 0;
}

/* Fill Item, including its inner struct. */
EXPORT void ffi_layout_fill_nested(ffi_layout_nested *item)
{
    item->tag = 9;
    ffi_layout_fill_padding(&item->inner);
    item->tail = -2;
}

/* Fill Item and every array element. */
EXPORT void ffi_layout_fill_arrays(ffi_layout_arrays *item)
{
    for (int i = 0; i < 3; ++i) {
        item->bytes[i] = (uint8_t)(10 + i);
    }
    item->words[0] = -1;
    item->words[1] = 1000000;
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            item->grid[row][col] = (uint8_t)(row * 3 + col);
        }
    }
    item->ratio = 0.5f;
}

/* Return 1 when Item holds the values that the FPAS test writes. */
EXPORT int32_t ffi_layout_check_arrays(const ffi_layout_arrays *item)
{
    int ok = item->bytes[0] == 1 && item->bytes[1] == 2 && item->bytes[2] == 3 &&
             item->words[0] == 4 && item->words[1] == 5 && item->ratio == 6.25f;
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            ok = ok && item->grid[row][col] == (uint8_t)(20 + row * 3 + col);
        }
    }
    return ok;
}

/* Fill Item with values that cross the packed member boundaries. */
EXPORT void ffi_layout_fill_packed(ffi_layout_packed *item)
{
    item->small = 1;
    item->word = 0x11223344u;
    item->half = 0x5566u;
}

/* Fill the over-aligned structs. */
EXPORT void ffi_layout_fill_aligned(ffi_layout_aligned *item, ffi_layout_wide *wide)
{
    item->small = 3;
    item->payload.word = 4;
    item->payload.last = 5;
    wide->small = 6;
    wide->half = 7;
}

/* Fill Item with target-dependent values. */
EXPORT void ffi_layout_fill_target(ffi_layout_target *item)
{
    item->c = 'A';
    item->l = -5;
    item->ul = 4000000000u;
    item->size = sizeof(ffi_layout_target);
    item->diff = -77;
    item->wide = (wchar_t)0x263a;
}

/* Point Item at Data and Padding and count Count. */
EXPORT void ffi_layout_fill_pointers(ffi_layout_pointers *item, const uint8_t *data,
                                     ffi_layout_padding *padding, int32_t count)
{
    item->data = data;
    item->item = padding;
    item->opaque = NULL;
    item->count = count;
}

/* Return the sum of Count bytes at Data. */
EXPORT int64_t ffi_layout_sum(const uint8_t *data, int32_t count)
{
    int64_t sum = 0;
    for (int32_t i = 0; i < count; ++i) {
        sum += data[i];
    }
    return sum;
}

/* Store Value at Target. */
EXPORT void ffi_layout_write_int(int32_t *target, int32_t value)
{
    *target = value;
}

/* Store Target in the pointer at Slot. */
EXPORT void ffi_layout_point(const uint8_t **slot, const uint8_t *target)
{
    *slot = target;
}

/* Return Byte unchanged. FPAS imports it with a _Bool result to test invalid bytes. */
EXPORT uint8_t ffi_layout_byte(uint8_t byte)
{
    return byte;
}

/* Return the negation of Flag. */
EXPORT _Bool ffi_layout_not(_Bool flag)
{
    return !flag;
}

/* Return the color after Color in the order red, green, blue, red. */
EXPORT enum ffi_layout_color ffi_layout_next_color(enum ffi_layout_color color)
{
    switch (color) {
    case FFI_RED: return FFI_GREEN;
    case FFI_GREEN: return FFI_BLUE;
    default: return FFI_RED;
    }
}

/* Return Value unchanged. FPAS imports it with an enum result to test unknown values. */
EXPORT int32_t ffi_layout_int(int32_t value)
{
    return value;
}
