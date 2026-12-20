/* [Documentation](../../../docs/pascal/std/interop-c.md#test-libraries) */

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

#pragma pack(push, 4)
/* Measure where the ABI places an explicitly aligned field after a byte. */
typedef struct {
    uint8_t tag;
    _Alignas(8) uint64_t value;
} PackedWide;

/* Isolate the alignment and trailing padding of the narrow field. */
typedef struct {
    uint8_t prefix[8];
    _Alignas(8) uint16_t value;
} PackedNarrow;

/* Reuse the measured offset for the original one-byte-tag FPAS record. */
typedef struct {
    uint8_t prefix[offsetof(PackedWide, value)];
    _Alignas(8) uint16_t value;
} PackedAligned;
#pragma pack(pop)

typedef union {
    uint64_t word;
    uint8_t bytes[8];
    _Bool flag;
} Number;

#pragma pack(push, 4)
typedef union {
    _Alignas(8) uint16_t half;
    uint8_t byte;
} PackedNumber;
#pragma pack(pop)

EXPORT size_t ffi_aggregates_number_size(void)
{
    return sizeof(Number);
}

EXPORT size_t ffi_aggregates_packed_number_size(void)
{
    return sizeof(PackedNumber);
}

EXPORT size_t ffi_aggregates_packed_number_alignment(void)
{
    return _Alignof(PackedNumber);
}

EXPORT void ffi_aggregates_fill_number(Number *number, uint64_t value)
{
    number->word = value;
}

/* Return the size in bytes of PackedWide. */
EXPORT size_t ffi_aggregates_packed_wide_size(void)
{
    return sizeof(PackedWide);
}

/* Return the alignment in bytes of PackedWide. */
EXPORT size_t ffi_aggregates_packed_wide_alignment(void)
{
    return _Alignof(PackedWide);
}

/* Return the value offset in bytes of PackedWide. */
EXPORT size_t ffi_aggregates_packed_wide_value_offset(void)
{
    return offsetof(PackedWide, value);
}

/* Return the size in bytes of PackedNarrow. */
EXPORT size_t ffi_aggregates_packed_narrow_size(void)
{
    return sizeof(PackedNarrow);
}

/* Return the alignment in bytes of PackedNarrow. */
EXPORT size_t ffi_aggregates_packed_narrow_alignment(void)
{
    return _Alignof(PackedNarrow);
}

/* Return the value offset in bytes of PackedNarrow. */
EXPORT size_t ffi_aggregates_packed_narrow_value_offset(void)
{
    return offsetof(PackedNarrow, value);
}

EXPORT size_t ffi_aggregates_packed_aligned_size(void)
{
    return sizeof(PackedAligned);
}

EXPORT size_t ffi_aggregates_packed_aligned_alignment(void)
{
    return _Alignof(PackedAligned);
}

EXPORT size_t ffi_aggregates_packed_aligned_value_offset(void)
{
    return offsetof(PackedAligned, value);
}

typedef struct {
    uint8_t tag;
    uint32_t length;
    uint16_t payload[];
} Packet;

/* Return the C byte offset of the first trailing element. */
EXPORT size_t ffi_aggregates_packet_offset(void)
{
    return offsetof(Packet, payload);
}

/* Fill the packet header and the trailing elements reserved by the caller. */
EXPORT void ffi_aggregates_fill_packet(Packet *packet, uint32_t count)
{
    packet->tag = 11;
    packet->length = count;
    for (uint32_t i = 0; i < count; ++i)
        packet->payload[i] = (uint16_t)(i + 22);
}

typedef struct {
    uint8_t tag;
    _Bool ready : 1;
    uint32_t level : 25;
    int16_t kind : 7;
    uint8_t tail;
} Flags;

EXPORT size_t ffi_aggregates_flags_size(void)
{
    return sizeof(Flags);
}

EXPORT size_t ffi_aggregates_flags_alignment(void)
{
    return _Alignof(Flags);
}

EXPORT size_t ffi_aggregates_flags_tail_offset(void)
{
    return offsetof(Flags, tail);
}

EXPORT void ffi_aggregates_fill_flags(Flags *flags)
{
    flags->tag = 11;
    flags->ready = 1;
    flags->level = 1234567;
    flags->kind = -17;
    flags->tail = 42;
}

EXPORT _Bool ffi_aggregates_flags_match(const Flags *flags)
{
    Flags expected;
    memset(&expected, 0, sizeof(expected));
    ffi_aggregates_fill_flags(&expected);
    return memcmp(flags, &expected, sizeof(expected)) == 0;
}

typedef struct { uint8_t value; } Byte;
typedef struct { uint16_t value; } Half;
typedef struct { uint8_t values[3]; } Triple;
typedef struct { uint32_t value; } Word;
typedef struct { int32_t value, remainder; } Quotient;
typedef struct { float values[3]; } Vector;
typedef struct { double fraction; uint64_t count; } Mixed;
typedef struct { uint64_t first, second; } Pair;
typedef struct { uint64_t values[4]; } Large;
typedef struct { _Alignas(32) uint64_t value; } Aligned;
typedef union { double fraction; uint64_t bits; } MixedUnion;

#pragma pack(push, 1)
typedef struct { uint8_t tag; double value; } Unaligned;
#pragma pack(pop)

EXPORT Byte ffi_aggregates_byte(Byte value)
{
    value.value += 1;
    return value;
}

EXPORT Half ffi_aggregates_half(Half value)
{
    value.value += 1;
    return value;
}

EXPORT Triple ffi_aggregates_triple(Triple value)
{
    value.values[1] += 1;
    return value;
}

EXPORT Word ffi_aggregates_word(Word value)
{
    value.value += 1;
    return value;
}

EXPORT Quotient ffi_aggregates_divide(int32_t value, int32_t divisor)
{
    return (Quotient){value / divisor, value % divisor};
}

EXPORT Vector ffi_aggregates_vector(Vector value)
{
    value.values[1] += 1.0f;
    return value;
}

static Mixed adjust(Mixed value, uint64_t extra)
{
    value.fraction += 0.5;
    value.count += extra;
    return value;
}

EXPORT Mixed ffi_aggregates_mixed(Mixed value, uint64_t extra)
{
    errno = EDOM;
    return adjust(value, extra);
}

typedef Mixed (*Adjust)(Mixed, uint64_t);
typedef Large (*Resize)(Large, uint64_t);
typedef Unaligned (*Pack)(Unaligned);

EXPORT Adjust ffi_aggregates_mixed_pointer(void)
{
    return adjust;
}

EXPORT Mixed ffi_aggregates_mixed_callback(Adjust callback, Mixed value)
{
    return callback(value, 3);
}

EXPORT Large ffi_aggregates_large(Large value, uint64_t extra)
{
    value.values[3] += extra;
    return value;
}

EXPORT Large ffi_aggregates_large_callback(Resize callback, Large value)
{
    return callback(value, 4);
}

EXPORT Unaligned ffi_aggregates_unaligned(Unaligned value)
{
    value.value += 1.0;
    return value;
}

EXPORT Unaligned ffi_aggregates_unaligned_callback(Pack callback, Unaligned value)
{
    return callback(value);
}

EXPORT Aligned ffi_aggregates_aligned(Aligned value)
{
    value.value += 1;
    return value;
}

EXPORT Pair ffi_aggregates_spill(uint64_t a, uint64_t b, uint64_t c, uint64_t d,
                                 uint64_t e, Pair pair, uint64_t last)
{
    return (Pair){pair.first + a + b + c + d + e, pair.second + last};
}

EXPORT MixedUnion ffi_aggregates_mixed_union(MixedUnion value)
{
    value.bits ^= UINT64_C(1);
    return value;
}
