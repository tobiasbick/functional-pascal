# Std.Chemistry.Stoichiometry

Import `Std.Chemistry.Stoichiometry` as `Stoichiometry`.
The unit balances neutral and ionic equations from explicit reactant and product lists using exact rational linear algebra.
See [Std.Chemistry](../chemistry.md) for formula parsing, element weights, molar masses, and solutions.

```pascal run
program StoichiometryPageDemo;

uses Std.Chemistry.Stoichiometry as Stoichiometry;
uses Std.Console as Console;

begin
  const Eq: Stoichiometry.BalancedEquation := Stoichiometry.BalanceFormulas(
    ['Al', 'H2SO4'],
    ['Al2(SO4)3', 'H2']
  ).Unwrap();
  const Ambiguous: boolean := Stoichiometry.BalanceFormulas(
    ['C', 'O2'],
    ['CO', 'CO2']
  ) is Error(Stoichiometry.ChemistryError.AmbiguousEquation(2));
  const Impossible: boolean := Stoichiometry.BalanceFormulas(
    ['H2', 'O2'],
    ['CO2']
  ) is Error(Stoichiometry.ChemistryError.ImpossibleEquation);

  Console.WriteLn(
    $"reactants=[{Eq.ReactantCoefficients[0]}, {Eq.ReactantCoefficients[1]}] products=[{Eq.ProductCoefficients[0]}, {Eq.ProductCoefficients[1]}]"
  );
  Console.WriteLn(
    $"checks={Eq.ElementChecks.Length()} ambiguous={Ambiguous} impossible={Impossible}"
  );
end;

end program;

```

```text stdout
reactants=[2, 3] products=[1, 3]
checks=4 ambiguous=true impossible=true
```

## Public API

- `Balance(Reactants, Products)` balances arrays of [`Formula.ParsedFormula`](../chemistry.md#stdchemistryformula) values.
- `BalanceFormulas(ReactantTexts, ProductTexts)` parses every formula string with `Formula.ParseSpecies` and calls `Balance`.
- Callers must pass reactants and products in separate, nonempty lists. The unit does not parse reaction arrow strings.
- `BalancedEquation` returns:
  - `ReactantCoefficients`: strictly positive `int64` coefficients matching the input reactant order.
  - `ProductCoefficients`: strictly positive `int64` coefficients matching the input product order.
  - `ElementChecks`: `ElementBalance` records sorted ascending by `AtomicNumber`, each proving equal positive `AtomsPerSide`.
  - `ChargePerSide` gives the common signed net charge in elementary charge units.

## Exact solver and verification

The solver builds a conservation matrix over exact [`Std.Math.Rational.Fraction`](../math/rational.md) entries:

1. Each row represents one element. For ions, an extra row holds net charges.
   The solver negates each entry in the product columns.
2. Exact Gauss-Jordan elimination reduces the matrix to reduced row echelon form (RREF) with zero floating-point rounding.
3. The solver requires a nullspace dimension (`Nullity = SpeciesCount - Rank`) of exactly `1`.
4. The basis vector is scaled by the least common multiple of its denominators using `int128` intermediates and divided by its overall GCD to produce the smallest positive whole-number coefficients.
5. The solver independently verifies equal positive atom totals and equal signed charge totals on both sides.

## Error classification

`Std.Chemistry.Stoichiometry` re-exports `ChemistryError` from the private `Std.Chemistry.Model` unit.

| `ChemistryError` variant | Condition |
| --- | --- |
| `EmptyEquation` | `Reactants` or `Products` is empty |
| `ImpossibleEquation` | `Nullity = 0`, any formula is empty, any reduced coefficient is nonpositive, or a conservation check fails |
| `AmbiguousEquation(Nullity)` | `Nullity > 1`, meaning multiple independent balanced equations exist |
| `CoefficientOverflow` | Exact rational arithmetic, LCM scaling, or final `int64` coefficient conversion overflowed |
| `LimitExceeded(Detail)` | Species count or matrix cell count overflowed `int64` |
| `UnsupportedNotation` / `InvalidFormula` | Propagated from `Formula.ParseSpecies` by `BalanceFormulas` |

## Ions and hydrates

Use a caret before each charge and a middle dot before water of hydration.
See [species notation](../chemistry.md#stdchemistryformula) for the accepted suffixes.

| Reactants | Products | Smallest whole coefficients |
| --- | --- | --- |
| `Fe^2+`, `Ce^4+` | `Fe^3+`, `Ce^3+` | `1, 1` and `1, 1`. Both sides have charge +6. |
| `CuSO4·5H2O` | `CuSO4`, `H2O` | `1` and `1, 5`. Both sides are neutral. |

The equation `Fe^2+ -> Fe^3+` has equal iron counts but unequal charges.
It returns `ImpossibleEquation`. The solver does not accept free electrons as species.

## Source

- [Stoichiometry solver](../../../../src/fpas/std/chemistry/stoichiometry.fpas)
- [Stoichiometry unit tests](../../../../tests/fpas/std/chemistry/stoichiometry.fpas)
