/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "text/utf8.h"

bool fpas_valid_scalar(uint64_t value)
{
    return value <= 0x10ffff && !(value >= 0xd800 && value <= 0xdfff);
}

size_t fpas_decode_scalar(const uint8_t *bytes, size_t length, uint32_t *scalar)
{
    if (length == 0) {
        return 0;
    }
    uint32_t lead = bytes[0];
    if (lead < 0x80) {
        *scalar = lead;
        return 1;
    }

    size_t width;
    uint32_t value;
    uint32_t minimum;
    if (lead >= 0xc2 && lead <= 0xdf) {
        width = 2;
        value = lead & 0x1f;
        minimum = 0x80;
    } else if (lead >= 0xe0 && lead <= 0xef) {
        width = 3;
        value = lead & 0x0f;
        minimum = 0x800;
    } else if (lead >= 0xf0 && lead <= 0xf4) {
        width = 4;
        value = lead & 0x07;
        minimum = 0x10000;
    } else {
        return 0;
    }

    if (width > length) {
        return 0;
    }
    for (size_t index = 1; index < width; ++index) {
        uint32_t byte = bytes[index];
        if ((byte & 0xc0) != 0x80) {
            return 0;
        }
        value = (value << 6) | (byte & 0x3f);
    }
    if (value < minimum || !fpas_valid_scalar(value)) {
        return 0;
    }
    *scalar = value;
    return width;
}

bool fpas_valid_utf8(const uint8_t *bytes, size_t length)
{
    while (length > 0) {
        uint32_t scalar;
        size_t width = fpas_decode_scalar(bytes, length, &scalar);
        if (width == 0) {
            return false;
        }
        bytes += width;
        length -= width;
    }
    return true;
}

size_t fpas_encode_scalar(uint64_t scalar, unsigned char bytes[4])
{
    if (!fpas_valid_scalar(scalar)) {
        return 0;
    }
    if (scalar < 0x80) {
        bytes[0] = (unsigned char)scalar;
        return 1;
    }

    size_t width = scalar < 0x800 ? 2 : scalar < 0x10000 ? 3 : 4;
    for (size_t index = width - 1; index > 0; --index) {
        bytes[index] = (unsigned char)(0x80 | (scalar & 0x3f));
        scalar >>= 6;
    }
    static const unsigned char prefix[] = {0, 0, 0xc0, 0xe0, 0xf0};
    bytes[0] = (unsigned char)(prefix[width] | scalar);
    return width;
}
