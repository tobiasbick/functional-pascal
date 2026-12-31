/* [Documentation](../../docs/pascal/program-structure/build/snapshot.md) */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef uint64_t u;

static void fpn_raw_fail(void)
{
    abort();
}

#include "lanes.h"
#include "real.h"

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Line %d: %s\n", __LINE__, #test); return 1; } } while (0)

static int products(void)
{
    for (int a = -128; a < 128; ++a) {
        for (int b = -128; b < 128; ++b) {
            int product = a * b;
            int high = product < 0 ? (product - 255) / 256 : product / 256;
            CHECK(mul_high((u)a, (u)b, 8, true) == (u)high);
            CHECK(mul_high((uint8_t)a, (uint8_t)b, 8, false) ==
                  (u)((uint8_t)a * (uint8_t)b / 256));
        }
    }
    CHECK(mul_high(UINT64_MAX, UINT64_MAX, 64, false) == UINT64_MAX - 1);
    CHECK(mul_high(UINT64_MAX, UINT64_MAX, 64, true) == 0);
    CHECK(mul_high(UINT64_C(1) << 63, 2, 64, true) == UINT64_MAX);
    return 0;
}

static int memory_ranges(void)
{
    uint8_t bytes[17] = {0};
    const uint64_t base = (uint64_t)(uintptr_t)bytes;
    CHECK(source_region(base, 1, 16));
    CHECK(!source_region(0, 0, 1));
    CHECK(!source_region(UINT64_MAX - 4, 5, 1));
    CHECK(!source_region(UINT64_MAX - 4, 1, 4));
    CHECK(source_region(UINT64_MAX - 4, 1, 3));
    source_store(base, 1, UINT64_C(0x0123456789abcdef), 8);
    CHECK(source_load(base, 1, 8) == UINT64_C(0x0123456789abcdef));
    source_copy(base + 3, base + 1, 8);
    CHECK(source_load(base, 3, 8) == UINT64_C(0x0123456789abcdef));
    source_zero(base + 3, 8);
    CHECK(source_load(base, 3, 8) == 0 && bytes[0] == 0 && bytes[1] == 0xef);
    source_store(span_element(base + 1, 2, 1, 8), 0, UINT64_C(0xfedcba9876543210), 8);
    CHECK(source_load(span_at(base, sizeof bytes, 9, 8), 0, 8) == UINT64_C(0xfedcba9876543210));
    CHECK(source_load(span_element(base + 1, 4, 2, 4), 0, 4) == UINT64_C(0x76543210));
    source_copy(0, 0, 0);
    source_zero(0, 0);
    return 0;
}

static int byte_stores(void)
{
    uint8_t bytes[35] = {0};
    for (unsigned width = 16; width <= 32; width *= 2) {
        span_write((u)bytes, sizeof bytes, 3, width, splat(227));
        for (unsigned i = 0; i < sizeof bytes; ++i)
            CHECK(bytes[i] == ((i >= 3 && i < 3 + width) ? 227 : 0));
        CHECK(byte_mask(span_read((u)bytes, sizeof bytes, 3, width), width) ==
              (width == 32 ? UINT32_MAX : UINT16_MAX));
    }
    return 0;
}

static int masks(void)
{
    uint8_t bytes[33] = {0};
    for (unsigned group = 0; group < 4; ++group) {
        for (unsigned mask = 0; mask < 256; ++mask) {
            for (unsigned bit = 0; bit < 8; ++bit)
                bytes[1 + 8 * group + bit] = (mask & (1u << bit)) ? (bit & 1 ? 128 : 255) : 1;
            lanes sample = span_read((u)bytes, sizeof bytes, 1, 32);
            lanes matches = or_bytes(equal_bytes(sample, splat(128)), equal_bytes(sample, splat(255)));
            u expected = (u)mask << (8 * group);
            CHECK(byte_mask(sample, 32) == expected);
            CHECK(byte_mask(matches, 32) == expected);
            CHECK(byte_mask(matches, 16) == (expected & 65535));
        }
        source_zero((u)(bytes + 1 + 8 * group), 8);
    }
    return 0;
}

int main(void)
{
    CHECK(products() == 0);
    CHECK(memory_ranges() == 0);
    CHECK(byte_stores() == 0);
    CHECK(masks() == 0);
    CHECK(rotate(1, 0, 64, false, false) == 1);
    CHECK(rotate(1, 65, 64, false, true) == (UINT64_C(1) << 63));
    CHECK(rotate(64, 1, 8, true, false) == (u)-128);
    CHECK(word_shift((u)-128, 9, 8, true, true, true) == (u)-64);
    CHECK(word_shift((u)-128, 9, 8, true, true, false) == 64);
    CHECK(permute(0x102, 16, false, false) == 0x201);
    CHECK(permute(3, 8, false, true) == 192);
    CHECK(in_mask(0, UINT64_MAX, 2) && !in_mask(64, 0, 1));
    CHECK(bit_length(256, 8) == 0 && bit_length(UINT64_MAX, 64) == 64);
    CHECK(ones(UINT64_MAX) == 64 && trailing(0, 16) == 16);
    CHECK(real_value(real_bits(-1.25)) == -1.25);
    return 0;
}
