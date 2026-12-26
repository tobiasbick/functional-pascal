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
