# Phase 7. Physics

Use [quantities](units.md), [physical vectors](linear.md) and [numerical solvers](numerics.md).
Start with a small set of formulas with explicit assumptions. Keep simulation state and time stepping in the caller.

## 7.1 Constants

Propose `Std.Physics.Constants` for typed constants from a pinned [CODATA edition](https://physics.nist.gov/cuu/Constants/).
Start with the speed of light in vacuum, Planck constant, gravitational constant, Boltzmann constant and Avogadro constant.
Include the molar mass constant for [chemical calculations](chemistry.md#93-molar-mass-and-solutions). Use the same edition for all related values.
Record the defining value or measured value, unit, uncertainty and edition under the [data rules](verification.md#maintain-reference-data).
Distinguish a defining value from its floating-point approximation. Keep local gravitational acceleration an explicit model input.

## 7.2 Mechanics and gravity

1. Add constant-velocity and constant-acceleration motion to `Std.Physics.Mechanics`.
2. Add force, momentum, impulse, work, kinetic energy, power and torque with typed inputs and results.
3. Specify static and sliding friction separately. Require a contact normal, normal force and the applicable coefficient.
4. Add point-mass attraction, circular orbit speed and escape speed to `Std.Physics.Gravity`.
5. Specify reference frames and sign conventions. Reject singular separations and unsupported mass or radius values.
6. Compare a closed-form trajectory with the phase 5 solvers over the same time interval.

For a body starting at rest with acceleration 2 m/s², verify 6 m/s and 9 m after 3 s.
Check work against the change in kinetic energy. Check equal and opposite forces for two isolated point masses.
Track energy drift across time steps for an orbit. Keep the numerical error separate from the model assumptions.

## 7.3 Add focused domains

| Proposed unit under `Std.Physics` | Initial scope | Boundary and reference case |
| --- | --- | --- |
| `Thermodynamics` | Sensible heat, ideal gas law and steady conduction | Use absolute temperature for gas laws and differences for heat. Check constant-volume pressure ratios. |
| `Electricity` | DC voltage, current, resistance, power and resistor networks | Check series and parallel networks. Define zero resistance and invalid divisors. |
| `Fluids` | Hydrostatic pressure, buoyancy and volume flow | Distinguish gauge and absolute pressure. Check depth zero and displaced volume. |
| `Optics` | Reflection, refraction and thin lenses | State the angle and focal length conventions. Test normal incidence and total internal reflection. |
| `Acoustics` | Wavelength, sound speed in a specified medium and Doppler shift | State the medium model and velocity signs. Test stationary source and observer. |

For each domain, document valid inputs and excluded effects before adding a formula.
Include a worked reference case, a limiting case and a rejected input for each operation.
Expose medium and material properties as parameters until a versioned source supplies them.

## 7.4 Integration and acceptance

- Use a portable motion example to compare analytic results with the solver. Report units and numerical error.
- Convert to [game world units](../../pascal/std/game/physics2d.md#choose-the-units) explicitly. Test rounding at different tick rates.
- Keep integer collision behavior and replay results unchanged. Leave the game library independent of continuous physics.
- Pass the wavelength and frequency cases to [signal processing](signal.md). Keep waveform processing separate from acoustic models.
- Release each domain after its [reference checks](verification.md) pass on both targets.

## 7.5 Measurements and verification (Windows x86-64)

### Scope and reference data

`Std.Physics.Constants` pins the [CODATA 2022](https://physics.nist.gov/cuu/Constants/) edition.
It defines five exact constants (`c`, `h`, `k_B`, `N_A`, `R`) and two measured constants (`G`, `M_u`).
Local gravitational acceleration `g` stays an explicit input parameter.
All eight public units share error reporting through the private `Std.Physics.Model` unit.

### Verification coverage

- `tests/fpas/std/physics-tests.fpasproj` runs 20 tests across all 8 units.
  It checks limiting cases, rejected inputs, ODE comparison with `Std.Math.DifferentialEquations`, and circular Kepler orbit energy tracking.
- `Tests.Native.Units.Physics` runs 3 native tests.
  They verify `FP3002` rejection for internal `Std.Physics.Model`, compile-time quantity mismatches, and relocated installed-SDK debug/release parity.
- The portable example `examples/std/physics/motion.fpas` demonstrates explicit `Std.Game` pixel and tick boundary conversions.

### `float128` to `float64` optimization study

The benchmark workload `benchmarks/std/physics/physics.fpas` compared two implementations on the same inputs:

| Implementation | Time | Allocations | Allocated bytes | ARC share | Leaked bytes |
| --- | --- | --- | --- | --- | --- |
| Before (`float128` boxed intermediates, per-call `Math.Ulp`) | `782.96 ms` | `2,720,308` | `260.4 MB` | `3.44%` | not recorded |
| After (hardware `float64`, shared `Model.Norm3`, sorted-mass Newton 3rd-law symmetry) | `57.62 ms` | `448,686` | `42.34 MB` | `2.83%` | `0` |

Moving to pure `float64` made the workload **13.6x faster** with **6.06x fewer** allocations.
For Phase 12: remaining allocations inside `Std.Physics.*` come mainly from boxed `result of (float64, PhysicsError)` returns in `Model.CheckedFloat64` and `Std.Units.Scale.ToFloat64` (`float128`).

### Final tuned Windows x86-64 benchmark

Measured with 6 full repeats (`--quick` `checksum=72810529` in `9.3 ms`; full `checksum=39041849`):

- **5-pair median:** default SIMD `337.15 ms` vs `FPAS_SIMD=scalar` `336.36 ms`.
  The workload is scalar-dominated, so both modes sit within noise.
- **Phase breakdown (SIMD):**
  - `mechanics_gravity_batch`: `123.1 ms`
  - `kepler_orbit_rk4_1000_steps`: `103.6 ms` (1,000 steps, 4,000 evaluations)
  - `kepler_orbit_rk45`: `26.5 ms` (165 steps, 991 evaluations, `3.9x` faster than RK4)
  - `domains_batch`: `82.9 ms`
- **Circular Kepler orbit relative specific orbital energy drift:** `RK4` `1.70e-12`, `RK45` `3.06e-10`.
- **Profiled run:** `2.86%` ARC, `0` leaked bytes.

### Open items

- Collect Linux x86-64 paired benchmark measurements.
- Hand off wavelength and frequency cases to Phase 8 signal processing.
