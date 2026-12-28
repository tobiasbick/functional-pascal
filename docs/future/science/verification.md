# Verification for scientific libraries

Apply these rules to each [science phase](README.md). Define the expected behavior before implementing an algorithm.
For the two studies, review the evidence from the library phases and record the decision. The delivery checklist applies to library changes.

## Define the contract

1. List inputs, output quantity, canonical unit, numeric representation, valid range and assumptions.
2. Specify the rounding rule, expected error and behavior outside the supported range.
3. Use distinct parameter types for incompatible quantities. Reserve contracts for obligations under the caller's control.
4. Return an expected error for invalid external input, unavailable data or failure to converge. Include useful context.
5. Document which failures follow the language's checked numeric behavior. Test limits before an operation that promises a recoverable error.

## Checked arithmetic

FPAS [arithmetic operators](../../pascal/language/basics/operators.md) report division by zero and overflow to infinity as `FP5101`.
Some [math routines](../../pascal/std/math.md#input-and-result-rules) report nonfinite results as `FP5206`.
For each recoverable failure, check the domain and range before evaluating the operation.
Use scaled intermediates where a direct product or difference can overflow despite a representable result.
Specify how to handle subnormal results, signed zero and nonzero inputs that round to zero.
Test values on both sides of each limit. Verify the expected error and the absence of a runtime diagnostic.
For a callback, specify which inputs the solver supplies and how it reports an error returned by the callback.

## Establish reference values

| Case | Evidence |
| --- | --- |
| Exact definition | Preserve the defining ratio or decimal. Compare exact results where the representation permits them. |
| Floating-point approximation | Use an independent calculation or a published value. Record precision and rounding. |
| Measurement | Retain the unit, source uncertainty and any stated coverage or interval. |
| Iterative algorithm | Check residual, iteration count, termination reason and behavior when the budget expires. |
| Simulation | Check a closed-form case, an invariant and the effect of reducing the time step. |

For approximate results, set absolute and relative tolerances before running the candidate.
Accept a value when the absolute error is at most `max(absoluteLimit, relativeLimit * abs(reference))`.
Express the absolute limit in the output unit. Use a separate bound for vectors or accumulated drift.
Check the comparison itself for overflow. Scale operands before subtracting opposite extremes or multiplying large bounds.
For a solver, specify separate limits for the residual and the error in the solution when a reference solution exists.
Keep physical uncertainty separate from numerical error. A round trip alone can hide a wrong conversion factor.

## Maintain reference data

- Record publisher, edition, retrieval date, source URL, applicable terms, source checksum and transformation rules.
- Check redistribution terms before including a dataset. Preserve required attribution in the distribution.
- Use a deterministic FPAS importer for data that needs transformation. Validate row counts, keys, ranges and missing values.
- Keep versioned fixtures independent of the importer. Review value, uncertainty and coverage changes before updating them.
- Publish a dataset identifier with results that depend on the edition. Keep normal builds and tests independent of network access.

## Verify a delivery

1. Follow the [namespace policy](../../specs/std-namespaces.md) and update SDK exports with each public unit.
2. Add positive and negative tests under `tests/fpas/`. Use `tests/native/` for ABI, runtime and installed SDK checks.
3. Add a portable example under `examples/std/` and an owning handbook page. Verify source links and documentation examples.
4. Run the [bootstrap checks](../../pascal/program-structure/build/bootstrap.md#verify-a-change) on x86-64 Windows and Linux.
5. Use native Windows tools on Windows. Use Linux tools and a Linux filesystem on Linux or WSL.
6. For expensive routines, use paired release measurements under the [benchmark suite](../../pascal/program-structure/cli/benchmarks.md). Save raw results under `.temp-data/`.
7. Record the input range, largest observed error, failed cases, timing, allocations, tested targets and open limitations.

Check optimized CPU paths against the scalar FPAS result under the same arithmetic rules.
Numerical tolerances for a model do not permit the compiler to change observable FPAS behavior.
Keep experiments that need a device separate from the CPU test suite.
