# Phase 12. Decision on compiler support for quantities

Revisit the [first compiler study](performance.md) with evidence from the [library phases](README.md).
Deliver a decision document. Compiler support remains optional. This phase makes no implementation changes.

## 12.1 Identify the remaining problem

1. Collect repeated conversions, invalid combinations, confusing diagnostics and missing result types from real examples.
2. Classify each case as a library gap, a representation cost or a type-system limitation.
3. Compare named routines, [generic records](../../pascal/language/types/generics.md) and compiler-assisted dimension checking on the same cases.
4. Recheck storage and execution costs against the phase 3 baseline. Track compiler optimization opportunities separately.
5. Continue to the type study only if the library cannot express an important rule or callers repeatedly lose a quantity distinction.
6. Otherwise, record a decision to keep the library design and close the study.

## 12.2 Specify the type rules

Represent a dimension in the study as seven signed exponents in a fixed [SI base quantity](https://www.bipm.org/en/measurement-units/si-base-units) order.
Specify exponent bounds and reject overflow during analysis. Start with integer powers.
Track quantity kind separately for equal dimensions with different meanings. Track absolute points separately from differences.

| Expression in mathematical notation | Required outcome |
| --- | --- |
| Length plus length in another unit | Length after conversion to the canonical representation |
| Length plus mass | Error at the incompatible operand |
| Length times length | Area |
| Displacement divided by duration | Velocity with the same vector shape |
| Length divided by length | Dimensionless ratio |
| Force dotted with displacement | Energy |
| Lever arm crossed with force | Torque |
| Energy plus torque | Error despite equal dimensions |
| Temperature minus temperature | Temperature difference |
| Temperature plus temperature | Error in the point model |
| Square root of area | Length for a valid numeric input |

Define how scalar factors, cancellation, roots and intermediate unnamed dimensions work.
Specify when a quantity kind needs an explicit conversion. Do not infer the meaning of a value from its dimension alone.
Keep unit symbols in external text separate from the language grammar.

## 12.3 Map the compiler work

Use the [compiler source map](../../pascal/program-structure/build/compiler-source.md) to estimate the following changes before implementation.

- Define type identity, generic inference, argument matching, equality, constant evaluation and public signatures across units.
- Keep all language checks in the shared parser and semantic driver. Record resolved operations and result types on the checked target.
- Specify cache keys and invalidation for type rules, unit metadata and imported signatures.
- Pass checked operations to lowering. Keep language diagnostics out of IR generation, SSA and backends. Use `FP9001` for broken lowering invariants.
- Check layout, reflection, debugging, C interoperability and array storage before removing compile-time metadata from runtime values.
- For any approved syntax, include the [bootstrap parser](../../pascal/program-structure/build/bootstrap-source.md#frontend), formatter, grammar, tooling and handbook in the same design.

## 12.4 Decide whether to proceed

For each rule, design [compiler tests](../../pascal/program-structure/build/compiler-tests.md) with matching `check` and `build` failures and a successful build.
Include cached checks, cross-unit calls, generic instantiations and exact source locations.
Compare proposed diagnostics and source complexity with the library examples.
Define how a separately approved prototype would compare build time, memory, executable size and generated instructions with the measured baseline.
Label estimates separately from measurements.

Recommend compiler support only if it resolves documented gaps while preserving quantity kinds and checked arithmetic.
If the library meets the requirements, finish with the library design and record the evidence.
Any language extension requires its own approved design. Obtain explicit user approval before changing FPAS syntax.
