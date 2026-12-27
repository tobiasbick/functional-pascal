# Std.Chemistry.Stoichiometry

Import `Std.Chemistry.Stoichiometry` as `Stoichiometry`.
The unit balances neutral chemical equations from explicit reactant and product lists using exact rational linear algebra.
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
- `BalanceFormulas(ReactantTexts, ProductTexts)` parses every formula string with `Formula.Parse` and calls `Balance`.
- Callers must pass reactants and products in separate, nonempty lists. The unit does not parse reaction arrow strings.
- `BalancedEquation` returns:
  - `ReactantCoefficients`: strictly positive `int64` coefficients matching the input reactant order.
  - `ProductCoefficients`: strictly positive `int64` coefficients matching the input product order.
  - `ElementChecks`: `ElementBalance` records sorted ascending by `AtomicNumber`, each proving equal positive `AtomsPerSide`.

## Exact solver and verification

The solver builds the atom-conservation matrix over exact [`Std.Math.Rational.Fraction`](../math/rational.md) entries:

1. Reactant atom counts contribute positively and product atom counts contribute negatively.
2. Exact Gauss-Jordan elimination reduces the matrix to reduced row echelon form (RREF) with zero floating-point rounding.
3. The solver requires a nullspace dimension (`Nullity = SpeciesCount - Rank`) of exactly `1`.
4. The basis vector is scaled by the least common multiple of its denominators using `int128` intermediates and divided by its overall GCD to produce the smallest positive whole-number coefficients.
5. `VerifyElementChecks` sums every element independently on both sides and checks equality and positivity before returning `Ok`.

## Error classification

`Std.Chemistry.Stoichiometry` re-exports `ChemistryError` from the private `Std.Chemistry.Model` unit.

| `ChemistryError` variant | Condition |
| --- | --- |
| `EmptyEquation` | `Reactants` or `Products` is empty |
| `ImpossibleEquation` | `Nullity = 0`, any formula is empty, any reduced coefficient is nonpositive, or a conservation check fails |
| `AmbiguousEquation(Nullity)` | `Nullity > 1`, meaning multiple independent balanced equations exist |
| `CoefficientOverflow` | Exact rational arithmetic, LCM scaling, or final `int64` coefficient conversion overflowed |
| `LimitExceeded(Detail)` | Species count or matrix cell count overflowed `int64` |
| `UnsupportedNotation` / `InvalidFormula` | Propagated from `Formula.Parse` by `BalanceFormulas` |

## Charged equations deferred

`Std.Chemistry.Formula` parses neutral, non-hydrated formulas and rejects charge signs with `UnsupportedNotation`.
Half-reactions and ionic equations with electron or net-charge balance are deferred out of scope for `Std.Chemistry.Stoichiometry`.

## Source

- [Stoichiometry solver](../../../../src/fpas/std/chemistry/stoichiometry.fpas)
- [Stoichiometry unit tests](../../../../tests/fpas/std/chemistry/stoichiometry.fpas)
