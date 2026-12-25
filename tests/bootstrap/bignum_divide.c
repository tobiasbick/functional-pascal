/* [Documentation](../../docs/pascal/program-structure/runtime/runtime-support.md#numeric-support) */

#include "numeric/bignum.h"

#include <stdio.h>

static int fail(const char *message)
{
    fprintf(stderr, "%s\n", message);
    return 1;
}

/* (2^64 + 4) / 2 is 2^63 + 2 and has a zero remainder. */
static int divides_when_the_quotient_shrinks(void)
{
    uint64_t numerator_limbs[2] = {4, 1};
    uint64_t divisor_limbs[1] = {2};
    uint64_t quotient_limbs[1] = {0};
    FpasBig numerator = {numerator_limbs, 2, 2, false};
    FpasBig divisor = {divisor_limbs, 1, 1, false};
    FpasBig quotient = {quotient_limbs, 0, 1, false};
    if (!fpas_big_divide(&numerator, &divisor, &quotient))
        return fail("quotient should fit after it shrinks");
    if (quotient.count != 1 || quotient.limb[0] != (UINT64_C(1) << 63) + 2)
        return fail("unexpected quotient");
    if (numerator.count != 0)
        return fail("expected a zero remainder");
    return 0;
}

/* (2^64 + 1) / 1 still needs two limbs, so a one-limb quotient is rejected intact. */
static int rejects_a_quotient_that_does_not_fit(void)
{
    uint64_t numerator_limbs[2] = {1, 1};
    uint64_t divisor_limbs[1] = {1};
    uint64_t quotient_limbs[1] = {99};
    FpasBig numerator = {numerator_limbs, 2, 2, false};
    FpasBig divisor = {divisor_limbs, 1, 1, false};
    FpasBig quotient = {quotient_limbs, 1, 1, false};
    if (fpas_big_divide(&numerator, &divisor, &quotient))
        return fail("expected a too-small quotient to fail");
    if (numerator.count != 2 || numerator.limb[0] != 1 || numerator.limb[1] != 1)
        return fail("numerator changed after a failed division");
    return 0;
}

/* (2^64 + 4) / (2^32 + 1) is 2^32 - 1 with a remainder of 5. */
static int divides_with_a_large_divisor_and_a_small_quotient(void)
{
    uint64_t numerator_limbs[2] = {4, 1};
    uint64_t divisor_limbs[1] = {(UINT64_C(1) << 32) + 1};
    uint64_t quotient_limbs[1] = {0};
    FpasBig numerator = {numerator_limbs, 2, 2, false};
    FpasBig divisor = {divisor_limbs, 1, 1, false};
    FpasBig quotient = {quotient_limbs, 0, 1, false};
    if (!fpas_big_divide(&numerator, &divisor, &quotient))
        return fail("expected large-divisor quotient to fit");
    if (quotient.count != 1 || quotient.limb[0] != UINT32_MAX)
        return fail("unexpected large-divisor quotient");
    if (numerator.count != 1 || numerator.limb[0] != 5)
        return fail("unexpected large-divisor remainder");
    return 0;
}

int main(void)
{
    int status = divides_when_the_quotient_shrinks();
    if (status != 0)
        return status;
    status = rejects_a_quotient_that_does_not_fit();
    if (status != 0)
        return status;
    return divides_with_a_large_divisor_and_a_small_quotient();
}
