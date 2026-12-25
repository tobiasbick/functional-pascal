# Scientific computing in FPAS

This proposal covers eight phases. All phases are open. Names for new units and types are provisional.
See the [standard library handbook](../../pascal/std/README.md) for available features.

## Goals

- Let callers enter a length in kilometers, calculate with meters and display the result in miles.
- Reject incompatible quantities at compile time when the types are known. Check external text when the program reads it.
- Share numerical routines across physical simulations, signal processing and chemistry.
- Keep reference data reproducible and usable offline with an installed SDK.

## Work order

| Phase | Deliverable | First acceptance case |
| --- | --- | --- |
| 1 | [Quantities and conversions](units.md) | A trip of 5 km in 1200 s gives 15 km/h. A mass cannot replace a length. |
| 2 | [Physical vectors](linear.md) | Rotate a velocity without losing its unit or applying a translation. |
| 3 | [Numerics and statistics](numerics.md) | Integrate a known function, solve a simple motion model and reproduce reference statistics. |
| 4 | [Physics](physics.md) | Predict motion with constant acceleration and compare it with a numerical solution. |
| 5 | [Transforms and signals](signal.md) | Recover a known tone and preserve filter state across audio blocks. |
| 6 | [Chemistry](chemistry.md) | Parse a grouped formula and calculate its molar mass with traceable data. |
| 7 | [Geography and astronomy](domains.md) | Reproduce reference distances and positions in specified coordinate systems. |
| 8 | [Optional compiler support](dimensions.md) | Decide whether compiler rules improve on the library without losing quantity distinctions. |

Review the phases in order. Deliver each independently useful part after its checks pass.
Use the [verification rules](verification.md) from the first experiment.
If a later phase exposes a missing operation, add it to the unit that owns the concept.

## Dependencies

- Phase 1 uses [Std.Time](../../pascal/std/time.md) and [Std.Math](../../pascal/std/math.md). It can start before the vector work.
- Phase 2 consumes [Std.Math.Linear](../../pascal/std/math/linear.md). Both share one scalar linear algebra implementation.
- Phase 3 keeps numerical algorithms independent of physical units. Phases 4 to 7 apply units at domain boundaries.
- Phase 5 reuses complex numbers. Phase 6 uses quantity conversions, exact fractions and versioned data.
- Phase 7 reuses angles, vectors, numerical solvers and physical constants. Phase 8 evaluates evidence from all earlier phases.

[Native SIMD and loop vectorization](../../pascal/program-structure/compiler/native-vector-loops.md) and [internal Vulkan compute](../../pascal/std/graphics/vulkan/compute.md) handle storage optimization, SIMD and GPU execution.
None of these features is a prerequisite for scalar scientific computing.
Keep phases 1 to 7 within existing FPAS syntax. Obtain explicit user approval before changing syntax or adding a third-party DLL.

## First delivery

Start with length, mass, duration and speed. Add conversions for meters, kilometers, international miles and kilometers per hour.
Prove the trip calculation, invalid arguments and text conversion errors before expanding the catalogue.
Keep unit text, formatting and reference data outside numerical loops.
Record precision, allocation costs and usability problems before proposing a compiler change.
