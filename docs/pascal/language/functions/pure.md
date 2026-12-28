# Pure functions (`pure function`)

A `pure function` guarantees that a call depends only on its input values and cannot change state visible outside the call.
The compiler checks this guarantee transitively across private helpers, imported units, closures, generic instantiations, and indirect calls.

## Declaration syntax

Place the contextual modifier `pure` immediately before `function`, after any `public` or `static` modifiers.
`pure` stays usable as an ordinary identifier in other positions.

```pascal fragment=declarations
pure function Double(Value: int64): int64;
begin
  return Value * 2;
end function;

type Transform = pure function(Value: int64): int64;
```

Use `pure function` for top-level functions, nested functions, instance methods, constraint methods and function types.
For a static method, write `static pure function`.

The parser rejects `pure procedure`, `pure static function`, `pure release` and external pure functions.
A pure declaration or function type cannot have a `var` parameter (`FP3077`).

## Referential transparency and value domain

For fixed inputs, receiver, and immutable captures, a pure call returns the same value, fails with the same language-defined diagnostic, or diverges consistently.
Evaluate the arguments in source order. A successful call on these values can be replaced by its result when storage identity remains unobservable.
If a caller observes object lifetime, preserve the original allocation and lifetime.

| Type | Status |
| --- | --- |
| `boolean`, integers, `char`, fieldless `enum` | Admitted |
| Subranges and `distinct` types | Admitted when the base type is admitted |
| `string`, `array`, `dict`, floating-point, `decimal` | Admitted with observed lifetime and numeric rules |
| Records, payload enums, `error`, `option`, `result` | Admitted when all fields, payloads, and arguments are admitted and non-owning |
| `pure function(...)` | Admitted when parameter and result types are admitted |
| `cpointer`, `opaque`, `Mem.Address`, owned resources, `Std.Memory.Weak`, `Std.Execution.*`, non-pure callables | Rejected (`FP3076`) |

Purity does not prove termination. A pure function can still fail with overflow, division by zero, `panic`, or a failed contract.
Equal managed values returned by independent calls keep independent storage identities when observed through [weak references](../../program-structure/compiler/native-heap.md#weak-references).
Signed zeroes remain observable through `Std.Math.SignBit`.

## Effects, helpers, and unit boundaries

Inside a `pure function`:

- Local variables, loops, recursion, and local updates are allowed.
- Calling a private helper that writes a `var` parameter is allowed only when the argument root is an isolated local binding of the pure function.
- Reads and writes of mutable globals, clocks, environment variables, files, console streams, raw memory, atomics, span stores, external C calls, and impure global `const` initializers are rejected (`FP3076`).
- Indirect calls require a static `pure function` type.
- Calls to public routines in another unit require an explicit `pure` declaration on the imported routine.
- Anonymous function expressions checked against an expected `pure function` type are checked for purity and immutable, admitted captures.
- A `pure function` value can be passed to an ordinary `function` parameter. An ordinary `function` value cannot be passed to a `pure function` parameter. Nested function types require an exact match.

The unit cache records purity, the origin of global constants and the positions of writable parameters that a routine can change.
The compiler follows writes through forwarded arguments and checks concrete type arguments after generic substitution.
If a private helper changes and breaks an exported pure promise, the compiler rejects the provider and refuses to reuse dependent cached builds.

## Standard library adoption

These modules declare verified `pure function` APIs:

- [`Std.Math.Integer`](../../../../src/fpas/std/math/integer.fpas): `WrappingAdd`, `WrappingSubtract`, `WrappingMultiply`, `CheckedAdd`, `CheckedSubtract`, `CheckedMultiply`, `Magnitude`, `Sign`, `Min`, `Max`, `Clamp`, `Gcd`, `Lcm`, `Sqrt`, `Permutations`, `Factorial`, `Combinations`.
- [`Std.Math.Bits`](../../../../src/fpas/std/math/bits.fpas): `Length`, `CountOnes`, `LeadingZeros`, `TrailingZeros`, `RotateLeft`, `RotateRight`, `ReverseBytes`, `Reverse`.
- [`Std.Time.Calendar`](../../../../src/fpas/std/time/calendar.fpas): `IsLeapYear`, `DaysInMonth`.
- [`Std.Graphics.Geometry`](../../../../src/fpas/std/graphics/geometry.fpas): `Grid.IsValid`, `Camera.IsValid`, `Rect.Contains`, `Viewport.IsValid`, `Fit`.
- [`Compiler.Source.Scanner.Lexeme`](../../../../src/fpas/compiler/compiler/source/scanner/lexeme.fpas): `IsDigit`, `IsNameStart`, `DigitValue`.

## Compiler optimization

The SSA optimizer can reuse a previous result when the earlier call dominates the later call and their inputs match.
The pure routine must have no captures. Its parameters and result must be unboxed scalars other than addresses.
This transformation preserves argument evaluation order, failure precedence, untaken branches, signed zero bits, and managed storage identities.
Unused pure calls are never deleted because purity does not prove termination.

## Diagnostics

| Code | Cause |
| --- | --- |
| `FP3076` | A pure function breaks its effect, global, capture, callback, cross-unit, or value-domain rules. The message includes a shortest path to the effect when available. |
| `FP3077` | A pure declaration or function type uses a `var` parameter or invalid modifier combination. |

## Implementation and tests

- [Purity checker](../../../../src/fpas/compiler/compiler/semantic/flow/effects/purity.fpas)
- [Language conformance tests](../../../../tests/fpas/compiler/conformance/language/purefunctions.fpas)
- [Three-unit cache transition tests](../../../../tests/fpas/compiler/conformance/analysis/purecache.fpas)
- [Native substitution tests](../../../../tests/native/runtime/pure_substitution.fpas)
- [Bootstrap parser tests](../../../../tests/bootstrap/purefunctions.fpas)
- [Weak-reference isolation tests](../../../../tests/native/runtime/weak_arc.fpas)

See [functions and procedures](README.md) and [values, effects and type inference](../semantics.md).
