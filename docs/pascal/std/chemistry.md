# Std.Chemistry

The `Std.Chemistry` family provides element and isotope catalogues, neutral formula parsing, interval-aware molar masses, and typed solution calculations over [`Std.Units`](units.md).
This page covers `Std.Chemistry.Elements`, `Std.Chemistry.Isotopes`, `Std.Chemistry.Formula`, `Std.Chemistry.MolarMass`, and `Std.Chemistry.Solutions`.
See [Std.Chemistry.Stoichiometry](chemistry/stoichiometry.md) for exact chemical equation balancing.

```pascal run
program ChemistryPageDemo;

uses Std.Chemistry.Elements as Elements;
uses Std.Chemistry.Formula as Formula;
uses Std.Chemistry.Isotopes as Isotopes;
uses Std.Chemistry.MolarMass as MolarMass;
uses Std.Chemistry.Solutions as Solutions;
uses Std.Console as Console;
uses Std.Units as Units;

begin
  const Water: Formula.ParsedFormula := Formula.Parse('H2O').Unwrap();
  const Mass: MolarMass.MolarMassResult := MolarMass.Calculate(Water).Unwrap();
  const Deuterium: Isotopes.Isotope := Isotopes.ByNuclide(1, 2).Unwrap();
  const Oxygen16: Isotopes.Isotope := Isotopes.ByNuclide(8, 16).Unwrap();
  const Heavy: MolarMass.MolarMassResult := MolarMass.CalculateFromIsotopes(
    Water,
    [Deuterium, Oxygen16]
  ).Unwrap();
  const Vol: Units.Volume := Units.Volume.FromLiters(2.0).Unwrap();
  const Conc: Units.AmountConcentration := Solutions.AmountConcentration(
    Units.AmountOfSubstance.FromMoles(0.5),
    Vol
  ).Unwrap();
  const Diluted: Units.AmountConcentration := Solutions.DiluteAmount(
    Conc,
    Vol,
    Units.Volume.FromLiters(5.0).Unwrap()
  ).Unwrap();
  const MassConc: Units.MassConcentration := Solutions.MassConcentration(
    Units.Mass.FromGrams(9.0).Unwrap(),
    Vol
  ).Unwrap();

  Console.WriteLn($"edition={Elements.Edition} count={Elements.ElementCount}");
  Console.WriteLn(
    $"H2O: M_r={Mass.NominalRelativeMass:F4} interval={Mass.HasIntervalWeight} D2O={Heavy.NominalRelativeMass:F6}"
  );
  Console.WriteLn(
    $"c1={Conc.ToMolesPerLiter().Unwrap():F2} mol/L c2={Diluted.ToMolesPerLiter().Unwrap():F2} mol/L rho={MassConc.ToGramsPerLiter().Unwrap():F1} g/L"
  );
end;

end program;

```

```text stdout
edition=IUPAC CIAAW 2021 count=118
H2O: M_r=18.0153 interval=true D2O=20.023118
c1=0.25 mol/L c2=0.10 mol/L rho=4.5 g/L
```

## Shared error model

All public `Std.Chemistry.*` units re-export `ChemistryError` from the private `Std.Chemistry.Model` unit.
Routines return `result of (T, ChemistryError)` for recoverable lookup, syntax, domain, stoichiometry, and range failures.

| `ChemistryError` variant | Meaning |
| --- | --- |
| `UnknownElement(Symbol)` | No IUPAC element matched the case-sensitive `Symbol` |
| `InvalidAtomicNumber(AtomicNumber)` | `AtomicNumber` fell outside `1..118` |
| `UnknownIsotope(AtomicNumber, MassNumber)` | No curated nuclide matched the requested pair |
| `MissingAtomicWeight(AtomicNumber, Symbol)` | The element has no standard atomic weight in CIAAW 2021 |
| `MissingIsotopeMass(AtomicNumber, MassNumber)` | The curated nuclide has no atomic mass |
| `InvalidFormula(Position, Kind, Detail)` | Lexical or structural formula failure at byte offset `Position` |
| `UnsupportedNotation(Position, Detail)` | Charge, hydrate, or bracket notation outside the supported subset |
| `CountOverflow(Position)` | Formula count expansion overflowed `int64` |
| `LimitExceeded(Detail)` | Formula or equation exceeded a safety limit |
| `NonPositiveVolume` | A strictly positive volume parameter was zero or negative |
| `NonPositiveValue` | A strictly positive numeric parameter was zero or negative |
| `NegativeValue` | A nonnegative parameter was negative |
| `ZeroDivisor` | A quotient received a zero divisor |
| `EmptyEquation` | An equation had no reactants or no products |
| `ImpossibleEquation` | No strictly positive stoichiometric balance exists |
| `AmbiguousEquation(Nullity)` | Multiple independent balance vectors exist (`Nullity > 1`) |
| `CoefficientOverflow` | Exact integer coefficient reduction overflowed `int64` |
| `OutOfRange` | An intermediate or output value exceeded finite `float64` bounds |

## Std.Chemistry.Elements

Import `Std.Chemistry.Elements` as `Elements`.
The offline table pins all `ElementCount` (`118`) IUPAC elements to `Edition` (`'IUPAC CIAAW 2021'`) with `SourceUrl`.

- `ByAtomicNumber(Z)` looks up elements `1..118` in constant time.
- `BySymbol(Symbol)` performs exact, case-sensitive IUPAC symbol lookup. `'Na'` succeeds; `'na'` returns `UnknownElement`.
- `All()` returns all 118 elements ordered by atomic number.
- `IsValidCatalogue()` verifies numbering, round-trip symbol lookup, and numeric invariants.

`StandardAtomicWeight` separates three distinct representations:

- `ValueWithUncertainty(Value, Uncertainty)`: a single reported weight with symmetric standard uncertainty.
- `Interval(Lower, Upper)`: a closed interval `[Lower, Upper]` reflecting natural terrestrial variation (for example, `H`, `C`, `O`, `S`).
- `Missing`: radioactive elements without a conventional terrestrial standard atomic weight (for example, `Tc`, `Pm`).

## Std.Chemistry.Isotopes

Import `Std.Chemistry.Isotopes` as `Isotopes`.
The curated offline table tracks mass and abundance provenance separately:

- `AbundanceEdition` (`'IUPAC CIAAW 2021'`) and `AbundanceSourceUrl` describe natural mole fractions.
- `MassEdition` (`'AME2020 (Wang et al., Chinese Physics C 45, 030003)'`) and `MassSourceUrl` describe nuclide masses in daltons.
- `Isotope.MassNumber` stores the integer nucleon count `A = Z + N` separately from measured atomic `Mass`.
- `IsotopeAbundance` distinguishes `ValueWithUncertainty`, `Interval`, `SyntheticOrTrace`, and `Missing`.
- `ByNuclide(Z, A)`, `BySymbolAndMassNumber(Symbol, A)`, `ForElement(Z)`, and `All()` query the catalogue.
- `AbundancesPermitCompleteComposition(Items)` checks that a single-element nuclide set has valid known abundances, no `Missing` entry, at least one measured or interval abundance, and summed bounds compatible with `1.0`.

## Std.Chemistry.Formula

Import `Std.Chemistry.Formula` as `Formula`.
`Parse` and `ParseWithLimits` parse neutral, non-hydrated chemical formulas with element symbols, positive integer subscripts, and nested parentheses.

- `ParsedFormula.Elements` returns unique `ElementCount` entries sorted ascending by `AtomicNumber`.
- `ParsedFormula.DisplayOrder` preserves first-appearance order in `Source`.
- `CountOf(AtomicNumber)`, `CountOfSymbol(Symbol)`, and `DistinctElements()` inspect aggregated counts.
- `FormulaLimits.DefaultLimits()` sets `MaxInputLength := 256`, `MaxNestingDepth := 16`, `MaxTotalAtoms := 1000000`, and `MaxAtomCount := 1000000`.
- `UnsupportedNotation` explicitly rejects charge signs (`+`, `-`, `^`), hydrate separators (`.`, `·`), and brackets (`[`, `]`, `{`, `}`).
- `InvalidFormula` reports `Empty`, `InvalidCount` (including leading zeros), `UnknownElement`, `MissingDelimiter`, `UnexpectedDelimiter`, `UnexpectedCharacter`, and `EmptyGroup`.

## Std.Chemistry.MolarMass

Import `Std.Chemistry.MolarMass` as `MolarMass`.
The unit separates dimensionless relative formula mass (`M_r`) from physical `Units.MolarMass` (`M = M_r * M_u`) using `Constants.MolarMassConstant()`.

- `Calculate(Composition)` uses CIAAW 2021 weights and returns `MissingAtomicWeight` if an element has no standard weight.
- `CalculateWithOverrides(Composition, Overrides, OverrideEdition)` validates each `WeightOverride` to supply missing weights or sample-specific values.
  When at least one override applies and `OverrideEdition` is nonempty, `Edition` records `Elements.Edition + ' + ' + OverrideEdition`.
- `CalculateFromIsotopes(Composition, SelectedIsotopes)` matches each element's atomic number to a caller-selected `Isotopes.Isotope`, sets `HasIntervalWeight := false`, and sets `Edition := Isotopes.MassEdition`.
- Repeated occurrences of an element are merged in `Composition.Elements` before propagation so their weight uncertainties stay 100% correlated.
- `RelativeBounds` preserves the closed interval `[sum n_i * low_i, sum n_i * high_i]`.
- `MolarMassStandardUncertaintyKgPerMol` combines relative mass uncertainty and `u(M_u)` independently through [`Std.Math.Statistics`](math/statistics.md).

## Std.Chemistry.Solutions

Import `Std.Chemistry.Solutions` as `Solutions`.
The unit keeps amount concentration (`Units.AmountConcentration`, canonical `mol/m^3`) and mass concentration (`Units.MassConcentration`, canonical `kg/m^3`) strictly separate.
All routines require finite inputs, nonnegative amounts/masses/concentrations, and strictly positive solution volumes.

| Routine | Formula |
| --- | --- |
| `AmountConcentration(Solute, SolutionVolume)` | `c = n / V` |
| `SoluteAmount(Concentration, SolutionVolume)` | `n = c * V` |
| `MassConcentration(Solute, SolutionVolume)` | `rho = m / V` |
| `SoluteMass(Concentration, SolutionVolume)` | `m = rho * V` |
| `MassConcentrationFromAmount(Concentration, MolarMass)` | `rho = c * M` |
| `AmountConcentrationFromMass(Concentration, MolarMass)` | `c = rho / M` |
| `DiluteAmount(InitialConcentration, InitialVolume, FinalVolume)` | `c2 = c1 * (V1 / V2)` with `V2 >= V1` |
| `DiluteMass(InitialConcentration, InitialVolume, FinalVolume)` | `rho2 = rho1 * (V1 / V2)` with `V2 >= V1` |
| `RequiredInitialVolumeForAmount(Initial, Target, FinalVolume)` | `V1 = (c2 / c1) * V2` with `c2 <= c1` |
| `RequiredInitialVolumeForMass(Initial, Target, FinalVolume)` | `V1 = (rho2 / rho1) * V2` with `rho2 <= rho1` |

`DiluteAmount` and `DiluteMass` model ideal dilution conserving solute amount (`c1 * V1 = c2 * V2`) or solute mass (`rho1 * V1 = rho2 * V2`).
See the [reaction and solution example](../../../examples/std/chemistry/reaction_solution.fpas) for an end-to-end demonstration.

## Source

- [Shared chemistry model](../../../src/fpas/std/chemistry/model.fpas)
- [Element catalogue](../../../src/fpas/std/chemistry/elements.fpas)
- [Isotope catalogue](../../../src/fpas/std/chemistry/isotopes.fpas)
- [Formula parser](../../../src/fpas/std/chemistry/formula.fpas)
- [Molar mass calculation](../../../src/fpas/std/chemistry/molarmass.fpas)
- [Solution calculations](../../../src/fpas/std/chemistry/solutions.fpas)
- [Element and isotope unit tests](../../../tests/fpas/std/chemistry/elements_isotopes.fpas)
- [Formula unit tests](../../../tests/fpas/std/chemistry/formula.fpas)
- [Molar mass and solution unit tests](../../../tests/fpas/std/chemistry/molarmass_solutions.fpas)
- [Native chemistry tests](../../../tests/native/units/chemistry.fpas)
- [Reaction and solution example](../../../examples/std/chemistry/reaction_solution.fpas)
- [Chemistry benchmark](../../../benchmarks/std/chemistry/chemistry.fpas)
