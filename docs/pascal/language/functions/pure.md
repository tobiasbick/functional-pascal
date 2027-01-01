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

Fix the target, receiver, arguments and immutable captures. A pure call then returns the same value, fails in the same way, or diverges.
Evaluate argument expressions in source order. They can have effects even when the function is pure.
After a successful call, you can substitute its result if all observations remain the same.
These observations include object identity, lifetime, iteration order and numeric representation.

| Type | Status |
| --- | --- |
| `boolean`, integers, `char`, fieldless `enum` | Admitted |
| Subranges and `distinct` types | Admitted when the base type is admitted |
| `string`, `array`, `dict`, floating-point, `decimal` | Admitted with observed lifetime and numeric rules |
| Records, payload enums, `error`, `option`, `result` | Admitted when all fields, payloads, and arguments are admitted and non-owning |
| `pure function(...)` | Admitted when parameter and result types are admitted |
| `cpointer`, `opaque`, `Mem.Address`, owned resources, `Std.Memory.Weak`, `Std.Execution.*`, non-pure callables | Rejected (`FP3076`) |

Purity does not prove termination. A pure function can still fail with overflow, division by zero, `panic`, or a failed contract.
When [weak references](../../program-structure/compiler/native-heap.md#weak-references) can observe independent allocations, the compiler must preserve those allocations.
This rule also applies to an array inside a record or closure. A dictionary exposes its insertion order.
The [numeric types](../basics/primitive-types.md) include subnormal values and both signed zeroes.
`Std.Math.SignBit` distinguishes the zeroes. A nonfinite result fails with `FP5101`.
The guarantee excludes external math calls and comparisons between different targets.

## Effects, helpers, and unit boundaries

Inside a `pure function`:

- Local variables, loops, recursion, and local updates are allowed.
- Calling a private helper that writes a `var` parameter is allowed only when the argument root is an isolated local binding of the pure function.
- Reads and writes of mutable globals, clocks, environment variables, files, console streams, raw memory, atomics, span stores, external C calls, and impure global `const` initializers are rejected (`FP3076`).
- An indirect call through a stored function value requires a `pure function` type.
- A call across units requires an explicit `pure` declaration or a checked [generic application](#generic-callbacks).
- Anonymous function expressions checked against an expected `pure function` type are checked for purity and immutable, admitted captures.
- A `pure function` value can be passed to an ordinary `function` parameter. An ordinary `function` value cannot be passed to a `pure function` parameter. Nested function types require an exact match.

The compiler checks field defaults, iterator methods, release procedures, contract expressions and concrete constraint methods.
It checks each intrinsic by its resolved unit and operation. A user method named `Length` must pass the usual checks.
The unit cache records purity, the origin of global constants, writable parameter positions and callback requirements.
The compiler follows writes through forwarded arguments and checks concrete type arguments after generic substitution.
If a private helper changes and breaks an exported pure promise, the compiler rejects the provider and refuses to reuse dependent cached builds.

## Generic callbacks

The compiler can check a direct call to a generic function such as [`Arrays.Map`, `Filter` or `Fold`](../../std/collections/arrays.md).
The generic function keeps its ordinary signature. The proof applies to one call with specific arguments.

1. The generic function must have no writable or escaping parameters.
2. The compiler follows direct calls and forwarded parameters to each callback invocation. It must account for every ordinary callback.
3. Each callback must be a checked pure function or an inline function with a checked body and immutable captures.
4. The remaining operations and concrete types must pass the same checks as a pure declaration.

The compiler uses parameter positions after it binds named arguments.
Passing a pure function through an ordinary function variable loses the guarantee.
An unrelated function with the same signature cannot supply it.
Ordinary callers can still use effectful callbacks. A parallel generator has no purity guarantee.

The example selects values above a captured limit and adds them from left to right.

```pascal run
program SumAbove;

uses Std.Collections.Arrays as Arrays;
uses Std.Console as Console;

pure function Add(Total: int64; Item: int64): int64;
begin
  return Total + Item;
end function;

pure function Sum(Items: array of int64; Limit: int64): int64;
begin
  const Kept: array of int64 := Arrays.Filter(
    Items, function(Item: int64): boolean begin
      return Item > Limit;
    end function
  );
  return Arrays.Fold(Kept, 0, Add);
end function;

begin
  Console.WriteLn($'{Sum([3, 1, 4], 2)}');
end;

end program;

```

```text stdout
7
```

[`RoutineInfo.AsCallable`](../../std/reflection.md) compares checked function types.
If the requested type promises purity and the routine has no such promise, the lookup returns `None`.

## Standard library adoption

These modules declare verified `pure function` APIs:

- [`Std.Math.Integer`](../../../../src/fpas/std/math/integer.fpas): `WrappingAdd`, `WrappingSubtract`, `WrappingMultiply`, `CheckedAdd`, `CheckedSubtract`, `CheckedMultiply`, `Magnitude`, `Sign`, `Min`, `Max`, `Clamp`, `Gcd`, `Lcm`, `Sqrt`, `Permutations`, `Factorial`, `Combinations`.
- [`Std.Math.Bits`](../../../../src/fpas/std/math/bits.fpas): `Length`, `CountOnes`, `LeadingZeros`, `TrailingZeros`, `RotateLeft`, `RotateRight`, `ReverseBytes`, `Reverse`.
- [`Std.Math.Random`](../../std/math/random.md) provides `Seed` and `DrawUInt64`. Each draw returns a sample and the next state.
- [`Std.Time.Calendar`](../../../../src/fpas/std/time/calendar.fpas): `IsLeapYear`, `DaysInMonth`.
- [`Std.Graphics.Geometry`](../../../../src/fpas/std/graphics/geometry.fpas): `Grid.IsValid`, `Camera.IsValid`, `Rect.Contains`, `Viewport.IsValid`, `Fit`.
- [`Compiler.Source.Scanner.Lexeme`](../../../../src/fpas/compiler/compiler/source/scanner/lexeme.fpas): `IsDigit`, `IsNameStart`, `DigitValue`.
- [`Compiler.Source.Diagnostics`](../../../../src/fpas/compiler/compiler/source/diagnostics.fpas) provides `Locate` for byte offsets in a source document.

## Compiler optimization

The SSA optimizer can reuse a previous result when the earlier call dominates the later call and their inputs match.
The pure routine must have no captures. Its parameters and result must be unboxed scalars other than addresses.
This transformation preserves argument evaluation order, failure precedence, untaken branches, signed zero bits, and managed storage identities.
The compiler can evaluate a direct integer or Boolean call with constant inputs if the available body returns within a fixed budget.
An unsupported operation, a possible trap or an exhausted budget preserves the call.
Purity alone never justifies removing an unused call, moving a call out of a loop or scheduling it in parallel.

## Diagnostics

| Code | Cause |
| --- | --- |
| `FP3076` | A pure function breaks its effect, global, capture, callback, cross-unit, or value-domain rules. The message includes a shortest path to the effect when available. |
| `FP3077` | A pure declaration or function type uses a `var` parameter or invalid modifier combination. |

## Implementation and tests

- [Purity checker](../../../../src/fpas/compiler/compiler/semantic/flow/effects/purity.fpas)
- [Generic callback analysis](../../../../src/fpas/compiler/compiler/semantic/flow/effects/conditional.fpas)
- [Language conformance tests](../../../../tests/fpas/compiler/conformance/language/purefunctions.fpas)
- [Generic calls](../../../../tests/fpas/compiler/conformance/language/conditionalpurity.fpas), [implicit operations](../../../../tests/fpas/compiler/conformance/language/pureoperations.fpas) and [reflection](../../../../tests/fpas/compiler/conformance/language/purereflection.fpas)
- [Three-unit cache transition tests](../../../../tests/fpas/compiler/conformance/analysis/purecache.fpas)
- [Generic and SDK cache transitions](../../../../tests/fpas/compiler/conformance/analysis/conditionalcache.fpas) and [summary validation](../../../../tests/fpas/compiler/conformance/analysis/puresummary.fpas)
- [Scanner and source location tests](../../../../tests/fpas/compiler/unit/puresource.fpas)
- [Native substitution tests](../../../../tests/native/runtime/pure_substitution.fpas)
- [Paired native programs](../../../../tests/native/runtime/pure_pairs.fpas) and [observation comparisons](../../../../tests/native/runtime/pureobservations.fpas)
- [Bootstrap parser tests](../../../../tests/bootstrap/purefunctions.fpas)
- [Weak-reference isolation tests](../../../../tests/native/runtime/weak_arc.fpas)

See [functions and procedures](README.md) and [values, effects and type inference](../semantics.md).
