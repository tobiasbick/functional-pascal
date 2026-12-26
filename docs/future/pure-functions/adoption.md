# Adoption in the standard library and compiler

Phase 5 of the [plan](README.md) applies the checker to real APIs.
These are candidates for the [coverage study](analysis.md#phase-2-measure-coverage).
Each public promise requires a successful proof and a regression test.

## First functions

| Candidate | What the case exercises | Expected result |
| --- | --- | --- |
| [Integer.Gcd](../../../src/fpas/std/math/integer.fpas) | Local mutation and a loop | `Gcd(48, 18)` returns `6`. Two zeroes return zero. |
| [Calendar.IsLeapYear and DaysInMonth](../../../src/fpas/std/time/calendar.fpas) | Private helpers, branching and an error value | February has 29 days in 2000 and 28 in 1900. Month 13 returns an error. |
| [Grid.IsValid and Rect.Contains](../../../src/fpas/std/graphics/geometry.fpas) | Methods with a value receiver | Reject a zero width. Include the left and top edges. Exclude the right and bottom edges. |
| [Scanner predicates](../../../src/fpas/compiler/compiler/source/scanner/lexeme.fpas) | Compiler code shared by multiple callers | `IsDigit` accepts codes 48 and 57. It rejects 47 and 58. |
| [Bits.CountOnes](../../../src/fpas/std/math/bits.fpas) | A constrained generic function | A signed minimum has one set bit. Check each supported width. |

Start with the scalar functions. Add methods and generic instances when their checks pass.
Change a private helper in a test fixture to read a clock.
Require a diagnostic at the exported promise with the path to the read.

## Contracts

Use [Geometry.Fit](../../../src/fpas/std/graphics/geometry.fpas) to trace its postcondition through `Viewport.IsValid`.
Check every input field, including the floating-point fields of the viewport.
Keep the method outside the first domain if a numeric proof is missing.

Inventory `requires` and `ensures` separately.
Group clauses by helper and distinguish a read of an argument from a read of mutable global state.
Before requiring purity in all clauses, classify each rejected clause and provide a migration for it.
Preserve existing `Error` and `None` results for invalid external input.
A contract failure would change the caller's recovery path.

## Cases that need more evidence

| Candidate | Requirement before adoption |
| --- | --- |
| [Arrays.Map, Filter and Fold](../../../src/fpas/std/collections/arrays.fpas) | Check the selected callback, element types, local buffer writes and result lifetime. Preserve callback order. |
| [Physics2D.World.Step](../../../src/fpas/std/game/physics2d.fpas) | Follow candidate selection and collision resolution. Prove that [Stop](../../../src/fpas/std/game/physics2d/solver.fpas) changes only the local actor copy. |
| [Diagnostics.Locate](../../../src/fpas/compiler/compiler/source/diagnostics.fpas) | Check the source array and returned path. Compare offsets at CR, LF and CRLF boundaries. |
| [Random.NextUInt64](../../../src/fpas/std/math/random.fpas) | Keep the writable API effectful. Evaluate a transition that takes a state value and returns the sample and next state together. |
| [MVU transitions](../../../src/fpas/std/ui/mvu.fpas) | First check a reducer that returns data. Separate creating a command from executing its work. Inspect captures before admitting deferred functions. |

For a simulation, supply the time step and initial state as values.
Compare independent runs with the same inputs and retain the original world for a second call.
For MVU, let the host supply time, external messages and completed work.
Keep scheduling, rendering and I/O in the host.

## Completion

Record accepted and rejected candidates with a reason for each decision.
Compare the results with the phase 2 inventory and report affected downstream callers.
Publish only the promises that pass the [runtime checks](runtime.md) and [verification matrix](verification.md).
Keep ordinary APIs available where an effect is part of their purpose.
