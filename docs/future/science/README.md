# Scientific computing in FPAS

This proposal covers twelve phases.
Phase 1 (Sections 1.1 to 1.7) is implemented in [Std.Units](../../pascal/std/units.md) and [Std.Units.Text](../../pascal/std/units/text.md).
It covers SI base units, absolute temperatures and temperature differences, geometry, motion, mechanics, electricity, chemistry, and canonical unit text.
Phase 2 is implemented in [Std.Units.Vectors](../../pascal/std/units/vectors.md).
It covers typed 2D and 3D positions, free vectors, unit directions, rotations, and rigid frame transforms.
The Windows x86-64 [Phase 3.1 scalar comparison](performance.md#35-phase-31-scalar-findings-windows-x86-64) and [Phase 3.2 physical vector comparison](performance.md#36-phase-32-physical-vector-findings-windows-x86-64) are implemented and measured in [performance.md](performance.md).
Phase 4 ([Std.Math.Linear.Dense](../../pascal/std/math/linear/dense.md)) implements dense storage and operations, partial-pivoting LU, Householder QR, and Cholesky, with Windows x86-64 measurements in [algebra.md](algebra.md#45-measurements-and-verification-windows-x86-64).
Phase 5 is implemented in [Std.Math.Rational](../../pascal/std/math/rational.md), [Std.Math.Numerics](../../pascal/std/math/numerics.md), [Std.Math.Interpolation](../../pascal/std/math/interpolation.md), [Std.Math.DifferentialEquations](../../pascal/std/math/differentialequations.md), and `Std.Math.LogGamma` ([Std.Math](../../pascal/std/math.md)), with Windows x86-64 measurements in [numerics.md](numerics.md#57-measurements-and-verification-windows-x86-64).
Phase 6 is implemented in [Std.Math.Statistics](../../pascal/std/math/statistics.md) and [Std.Math.Statistics.Distributions](../../pascal/std/math/statistics/distributions.md), with Windows x86-64 measurements in [statistics.md](statistics.md#64-measurements-and-verification-windows-x86-64).
Phase 7 is implemented in `Std.Physics.Constants`, `Std.Physics.Mechanics`, `Std.Physics.Gravity`, `Std.Physics.Thermodynamics`, `Std.Physics.Electricity`, `Std.Physics.Fluids`, `Std.Physics.Optics`, and `Std.Physics.Acoustics` ([physics.md](../../pascal/std/physics.md), [domains.md](../../pascal/std/physics/domains.md)), with Windows x86-64 measurements in [physics.md](physics.md#75-measurements-and-verification-windows-x86-64).
Phase 8 is implemented in [Std.Math.Transforms](../../pascal/std/math/transforms.md) and [Std.Signal](../../pascal/std/signal.md), with Windows x86-64 measurements in [signal.md](signal.md#85-measurements-and-verification-windows-x86-64).
Phase 9 is implemented in [Std.Chemistry](../../pascal/std/chemistry.md) (`Elements`, `Isotopes`, `Formula`, `MolarMass`, `Solutions`) and [Std.Chemistry.Stoichiometry](../../pascal/std/chemistry/stoichiometry.md), with Windows x86-64 measurements in [chemistry.md](chemistry.md#96-measurements-and-verification-windows-x86-64).
Phase 10 is implemented in [Std.Geography](../../pascal/std/geography.md), with Windows x86-64 measurements in [geography.md](geography.md#104-measurements-and-verification-windows-x86-64).
Phase 11 is implemented in [Std.Astronomy](../../pascal/std/astronomy.md), with Windows x86-64 measurements in [astronomy.md](astronomy.md#114-measurements-and-verification-windows-x86-64).
Linux paired measurements, remaining Phase 4 extensions (iterative symmetric eigensolver, SVD, and `Std.Math.Linear.Sparse`), and Phase 12 remain open.
Names for open units and types are provisional.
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
| 3 | [Performance and first compiler study](performance.md) | Compare one million raw and typed values. Classify costs and type errors. |
| 4 | [General linear algebra](algebra.md) | Solve a system that requires a row exchange. Check the residual and reject a singular system. |
| 5 | [Numerical methods](numerics.md) | Force adaptive integration to subdivide an interval. Verify the result and evaluation count. |
| 6 | [Statistics and probability](statistics.md) | Reproduce reference statistics and check a distribution tail independently. |
| 7 | [Physics](physics.md) | Predict motion with constant acceleration and compare it with a numerical solution. |
| 8 | [Transforms and signals](signal.md) | Recover a known tone and preserve filter state across audio blocks. |
| 9 | [Chemistry](chemistry.md) | Parse a grouped formula and calculate its molar mass with traceable data. |
| 10 | [Geography](geography.md) | Verify a surface distance across the antimeridian in a specified model. |
| 11 | [Astronomy](astronomy.md) | Reproduce a reference position for a specified frame, epoch and time scale. |
| 12 | [Decision on compiler support](dimensions.md) | Decide whether compiler rules improve on the library without losing quantity distinctions. |

Review the phases in order. Deliver each independently useful part after its checks pass.
Use the first acceptance case to check the design before expanding a phase. Schedule later extensions separately.
Use the [verification rules](verification.md) from the first experiment.
If a later phase exposes a missing operation, add it to the unit that owns the concept.

## Dependencies

- Phase 1 uses [Std.Time](../../pascal/std/time.md) and [Std.Math](../../pascal/std/math.md). It can start before the vector work.
- Phase 2 uses the fixed-size types in [Std.Math.Linear](../../pascal/std/math/linear.md). Phase 3 reviews measurements from both phases.
- Phase 4 uses the storage measurements to choose a layout for variable sizes. Phases 5 and 6 reuse its solvers.
- Phases 4 to 6 operate on numbers. Keep physical scales and result quantities explicit at domain boundaries.
- Phase 7 combines physical vectors and numerical solvers. Phase 8 uses [complex numbers](../../pascal/std/math/complex.md) and frequency conversions.
- Phase 9 uses exact fractions, physical constants and versioned data. Apply the phase 6 uncertainty rules to measured inputs.
- Phases 10 and 11 share angles and frames. Astronomy also uses time scales, gravity and numerical solvers.
- Phase 12 reviews the phase 3 findings against examples from later phases. Both studies document decisions and leave the compiler unchanged.

[Native SIMD and loop vectorization](../../pascal/program-structure/compiler/native-vector-loops.md) and [internal Vulkan compute](../../pascal/std/graphics/vulkan/compute.md) handle storage optimization, SIMD and GPU execution.
None of these features is a prerequisite for scalar scientific computing.
Use existing FPAS syntax throughout this plan. Obtain explicit user approval before changing syntax or adding a third-party DLL.
Require a separate use case and data review before adding another scientific domain.

## First delivery

Start with length, mass, duration and speed. Add conversions for meters, kilometers, international miles and kilometers per hour.
Prove the trip calculation, invalid arguments and text conversion errors before expanding the catalogue.
Keep unit text, formatting and reference data outside numerical loops.
Run the [scalar comparison](performance.md#31-scalar-quantities-in-phase-1) before selecting a permanent storage layout.
Record precision, allocation costs and usability problems before proposing a compiler change.
