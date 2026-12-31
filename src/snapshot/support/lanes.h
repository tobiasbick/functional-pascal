/* [Documentation](../../../docs/pascal/program-structure/build/snapshot.md) */
#ifndef FPAS_SNAPSHOT_LANES_H
#define FPAS_SNAPSHOT_LANES_H
#include "words.h"

typedef struct { uint64_t word[4]; } lanes;

static inline u span_at(u base, u count, u index, u width)
{
    if (!source_region(base, 0, count) || index > count || width > count - index)
        source_fail();
    return base + index;
}

static inline u span_element(u base, u count, u index, u size)
{
    if (!size || count > UINT64_MAX / size || index >= count)
        source_fail();
    return span_at(base, count * size, index * size, size);
}

static inline lanes span_read(u base, u count, u index, unsigned width)
{
    lanes result = {{0}};
    if (width > sizeof result.word) source_fail();
    source_memcpy(result.word, (const void *)span_at(base, count, index, width), width);
    return result;
}

static inline void span_write(u base, u count, u index, unsigned width, lanes value)
{
    if (width > sizeof value.word) source_fail();
    source_memcpy((void *)span_at(base, count, index, width), value.word, width);
}

static inline lanes splat(u value)
{
    lanes result;
    source_memset(result.word, (uint8_t)value, sizeof result.word);
    return result;
}

static inline lanes equal_bytes(lanes a, lanes b)
{
    /* Add within the low seven bits. The top bit now marks each nonzero byte. */
    const u low = UINT64_C(0x7f7f7f7f7f7f7f7f);
    for (unsigned i = 0; i < 4; ++i) {
        u x = a.word[i] ^ b.word[i];
        u equal = ~(((x & low) + low) | x) & ~low;
        a.word[i] = (equal >> 7) * 255;
    }
    return a;
}

static inline lanes or_bytes(lanes a, lanes b)
{
    for (unsigned i = 0; i < 4; ++i)
        a.word[i] |= b.word[i];
    return a;
}

static inline u byte_mask(lanes a, unsigned width)
{
    /* Gather eight high bits into one byte on the little-endian host. */
    if (width != 16 && width != 32) source_fail();
    u mask = 0;
    for (unsigned i = 0; i < width / 8; ++i) {
        u bits = (a.word[i] >> 7) & UINT64_C(0x0101010101010101);
        mask |= ((bits * UINT64_C(0x0102040810204080)) >> 56) << (8 * i);
    }
    return mask;
}

static inline u ones(u a)
{
    u n = 0;
    for (; a; a &= a - 1) ++n;
    return n;
}

static inline u trailing(u a, unsigned width)
{
    return a ? ones((a & (0 - a)) - 1) : width;
}
#endif
