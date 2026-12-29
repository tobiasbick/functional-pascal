# Std.Math.Random

Use `Std.Math.Random` for reproducible simulation, procedural generation, and
test data. Import the unit with `uses Std.Math.Random as Random;`.
The generator uses SplitMix64. Use [`Std.Crypto.Random`](../crypto/random.md) when you need secure random bytes.

Call `Seed(SeedValue: uint64)` to create a `Generator`.
The same seed and draw sequence reproduce the same results.
Give independent tasks their own state.

Use the [pure functions](../../language/functions/pure.md) `Seed` and `DrawUInt64` to keep previous states.
`DrawUInt64(State)` returns a `Draw` with the sample in `Value` and the next generator in `Next`.
Pass `Next` to the next call. The routines below advance a writable generator in place.

| Routine | Result |
| --- | --- |
| `NextUInt64(var State)` | A word across the entire `uint64` range |
| `Below(var State, Upper)` | A uniform `uint64` sample in `[0, Upper)`. Requires `Upper > 0`. |
| `Between(var State, Low, High)` | A uniform `int64` sample in `[Low, High)`. Requires `Low < High`. |
| `NextFloat64(var State)` | One of 2^53 equally spaced `float64` values in `[0, 1)` |
| `NextBoolean(var State)` | `true` or `false` with equal probability |

Bounded integer draws reject the excess portion of the word domain before
reducing it to the requested range. A draw can advance the state more than once.
The upper boundary is exclusive. For example, `Between(var State, 1, 7)`
produces the values 1 through 6.

[Source](../../../../src/fpas/std/math/random.fpas) ·
[Tests](../../../../tests/fpas/std/math/random.fpas) ·
[Std.Math](../math.md)
