/* [Documentation](../../../docs/pascal/program-structure/build/snapshot.md) */
#ifndef FPAS_SNAPSHOT_REAL_H
#define FPAS_SNAPSHOT_REAL_H
#include "words.h"

static inline double real_value(u value)
{
    double result;
    source_memcpy(&result, &value, sizeof result);
    return result;
}

static inline u real_bits(double value)
{
    u bits;
    source_memcpy(&bits, &value, sizeof bits);
    if (((bits >> 52) & 2047) == 2047)
        source_fail();
    return bits;
}
#endif
