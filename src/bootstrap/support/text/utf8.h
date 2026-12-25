/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_UTF8_H
#define FPAS_UTF8_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Validate length borrowed bytes as UTF-8 scalar text, including shortest forms. An empty span is
 * valid. */
bool fpas_valid_utf8(const uint8_t *bytes, size_t length);

/* Report whether value is a Unicode scalar. */
bool fpas_valid_scalar(uint64_t value);

/* Decode the first scalar and return its byte width. Return zero for invalid or empty input. */
size_t fpas_decode_scalar(const uint8_t *bytes, size_t length, uint32_t *scalar);

/* Write scalar as UTF-8 into bytes, returning one to four bytes. Invalid scalars return zero and
 * leave bytes unchanged. */
size_t fpas_encode_scalar(uint64_t scalar, unsigned char bytes[4]);

#endif
