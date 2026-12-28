# Std.Chemistry

The `Std.Chemistry` family provides element and isotope catalogues, formula parsing for neutral species, hydrates and ions, interval-aware molar masses, and typed solution calculations over [`Std.Units`](units.md).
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
edition=IUPAC CIAAW 2024 count=118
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
| `MissingAtomicWeight(AtomicNumber, Symbol)` | The element has no standard atomic weight in CIAAW 2024 |
| `MissingIsotopeMass(AtomicNumber, MassNumber)` | The curated nuclide has no atomic mass |
| `MissingSource(AtomicNumber)` | A supplied weight or selected isotope mass has no source label |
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
| `OutOfRange` | An arithmetic result exceeds the available range or the mass input has duplicate or inconsistent entries |

## Std.Chemistry.Elements

Import `Std.Chemistry.Elements` as `Elements`.
The offline table pins all `ElementCount` (`118`) IUPAC elements to `Edition` (`'IUPAC CIAAW 2024'`) with `SourceUrl`.

- `ByAtomicNumber(Z)` looks up elements `1..118` in constant time.
- `BySymbol(Symbol)` performs exact, case-sensitive IUPAC symbol lookup. `'Na'` succeeds; `'na'` returns `UnknownElement`.
- `All()` returns all 118 elements ordered by atomic number.
- `IsValidCatalogue()` verifies numbering, round-trip symbol lookup, and numeric invariants.

`StandardAtomicWeight` separates three distinct representations:

- `ValueWithUncertainty(Value, Uncertainty)`: a single reported weight with a symmetric uncertainty.
- `Interval(Lower, Upper)`: a closed interval `[Lower, Upper]` reflecting natural terrestrial variation (for example, `H`, `C`, `O`, `S`).
- `Missing`: radioactive elements without a conventional terrestrial standard atomic weight (for example, `Tc`, `Pm`).

## Std.Chemistry.Isotopes

Import `Std.Chemistry.Isotopes` as `Isotopes`.
The curated table contains 57 nuclides.
It covers the representative terrestrial isotopes of hydrogen through calcium, iron, copper and bismuth.
It also includes tritium, carbon-14 and technetium-98.

The catalogue records separate sources for masses and abundances.

- `AbundanceEdition` (`'IUPAC CIAAW 2024'`) and `AbundanceSourceUrl` describe natural mole fractions.
- `MassEdition` (AME2020) and `MassSourceUrl` describe nuclide masses in daltons.
- `Isotope.MassNumber` stores the integer nucleon count `A = Z + N` separately from measured atomic `Mass`.
- `IsotopeAbundance` distinguishes `ValueWithUncertainty`, `Interval`, `SyntheticOrTrace`, and `Missing`.
- `ByNuclide(Z, A)`, `BySymbolAndMassNumber(Symbol, A)`, `ForElement(Z)`, and `All()` query the catalogue.
- `AbundancesPermitCompleteComposition(Items)` checks that a set of distinct nuclides for one element has valid known abundances, no `Missing` entry, at least one measured or interval abundance, and summed bounds compatible with `1.0`.

## Reproduce the catalogues

**© CIAAW/IUPAC 2024.** The Commission on Isotopic Abundances and Atomic Weights publishes the two 2024 tables below.
The [CIAAW terms](https://ciaaw.org/impressum.htm) require attribution for reproduction and direct commercial users to the IUPAC Secretariat.

The Atomic Mass Data Center requests citations to both papers for the AME2020 evaluation.
See [W. J. Huang et al., Chinese Physics C 45, 030002 (2021)](https://doi.org/10.1088/1674-1137/abddb0)
and [M. Wang et al., Chinese Physics C 45, 030003 (2021)](https://doi.org/10.1088/1674-1137/abddaf).
The [AMDC distribution page](https://www-nds.iaea.org/amdc/) lists the data files.

The [FPAS importer](../../../tools/science/chemistry_import.fpas) checks the SHA-256 digest of each input retrieved on 2026-12-28.
The SDK contains the selected numeric values. Builds and tests require no network access.

| Publisher and dataset | Local file |
| --- | --- |
| [CIAAW, Standard Atomic Weights 2024](https://ciaaw.org/atomic-weights.htm) | `atomic-weights.htm` |
| [CIAAW, Isotopic Compositions of the Elements 2024](https://ciaaw.org/isotopic-abundances.htm) | `isotopic-abundances.htm` |
| [AMDC, AME2020 unrounded masses](https://www-nds.iaea.org/amdc/ame2020/mass_1.mas20.txt) | `mass_1.mas20.txt` |

1. Save all three files in one directory. Preserve the original bytes and line endings.
2. Run `fpas run tools/science/chemistry_import.fpas -- DIRECTORY` from the checkout.
3. Compare the output with the `Catalogue` case arms in the [isotope table](../../../src/fpas/std/chemistry/isotopes.fpas).
4. For a new edition, review all digest changes, source terms, element weights and generated rows.
   Verify the [independent fixtures](../../../tests/fpas/std/chemistry/elements_isotopes.fpas) before updating them.

The importer checks all 118 weight entries and matches nuclides by atomic number, mass number and symbol.
It preserves CIAAW intervals and expands parenthesized uncertainties in the last reported digits.
It converts AME mass fractions and uncertainties from microdaltons to daltons without rounding the decimal text.
It excludes estimated masses. Tritium and carbon-14 use `SyntheticOrTrace`. Technetium-98 has no representative abundance.

## Std.Chemistry.Formula

Import `Std.Chemistry.Formula` as `Formula`.
`Parse` and `ParseWithLimits` parse neutral, non-hydrated chemical formulas with element symbols, positive integer subscripts, and nested parentheses.

- `ParsedFormula.Elements` returns unique `ElementCount` entries sorted ascending by `AtomicNumber`.
- `ParsedFormula.DisplayOrder` preserves first-appearance order in `Source`.
- `CountOf(AtomicNumber)`, `CountOfSymbol(Symbol)`, and `DistinctElements()` inspect aggregated counts.
- `FormulaLimits.DefaultLimits()` sets `MaxInputLength := 256`, `MaxNestingDepth := 16`, `MaxTotalAtoms := 1000000`, and `MaxAtomCount := 1000000`.
- `Parse` and `ParseWithLimits` report `UnsupportedNotation` for charges, hydrates and bracketed isotopes.
- `InvalidFormula` reports `Empty`, `InvalidCount` (including leading zeros), `UnknownElement`, `MissingDelimiter`, `UnexpectedDelimiter`, `UnexpectedCharacter`, and `EmptyGroup`.

Use `ParseSpecies(Text)` or `ParseSpeciesWithLimits(Text, Limits)` for a neutral formula or one of these suffixes.

| Example | Interpretation |
| --- | --- |
| `Fe^3+` | One iron atom with `Charge = 3` |
| `NH4^+` | Four hydrogen atoms and one nitrogen atom with `Charge = 1` |
| `SO4^2-` | Sulfate with `Charge = -2` |
| `CuSO4·5H2O` | Five water molecules give ten hydrogen atoms and nine oxygen atoms in total |
| `CaSO4·H2O` | An omitted multiplier means one water molecule |

The caret separates a charge magnitude from atom counts. A missing magnitude means one.
Use the middle dot `·` (U+00B7) before a terminal water group.
The parser rejects `Fe3+`, `NH4+`, `CuSO4.5H2O`, mixed suffixes and other adducts.
Counts and multipliers must be positive integers without leading zeros.
Error positions and length limits use UTF-8 bytes.

## Std.Chemistry.MolarMass

Import `Std.Chemistry.MolarMass` as `MolarMass`.
The unit separates dimensionless relative formula mass (`M_r`) from physical `Units.MolarMass` (`M = M_r * M_u`) using `Constants.MolarMassConstant()`.

- `Calculate(Composition)` uses CIAAW 2024 weights and returns `MissingAtomicWeight` if an element has no standard weight.
- `CalculateWithOverrides(Composition, Overrides, OverrideEdition)` requires a nonblank `Source` for every `WeightOverride`.
  The result lists only the sources used, plus the optional override edition when an override applies.
- `CalculateFromIsotopes(Composition, SelectedIsotopes)` requires one measured isotope per element and a nonblank `MassSource`.
  The result lists the distinct mass sources. It uses no abundance data.
- All three functions accept neutral hydrates. They return `UnsupportedNotation` for ions because neutral atom masses omit electron corrections.
- `RelativeBounds` sums each lower and upper bound multiplied by its atom count.
  An interval contributes its midpoint to the nominal value and no statistical uncertainty.
- The uncertainty model treats each supplied symmetric uncertainty as one standard uncertainty.
  Repeated atoms of one element share a weight. Multiply the uncertainty by the atom count before combining independent elements in quadrature.
  `MolarMassStandardUncertaintyKgPerMol` also includes the independent uncertainty of `M_u`.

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
