# Verification for standard library changes

Use this checklist for each deliverable in the [eight-phase plan](README.md).
The checks describe future implementation work.

## Define the contract

- [ ] Name the caller, input, output, resource owner and supported targets.
- [ ] Check the public exports, compiler intrinsics, private helpers and tests before adding a unit.
- [ ] Record the format revision or protocol version, supported features, defaults and rejected features.
- [ ] State the unit of every limit and offset. Define the maximum, zero behavior and result at the boundary.
- [ ] Use [contracts](../../pascal/language/functions/contracts.md) for caller obligations and successful results.
- [ ] Return expected errors for malformed data, unavailable services and exhausted caller budgets.
- [ ] Specify which state, bytes and external effects remain after failure, cancellation or a partial write.
- [ ] Define who closes each [owned resource](../../pascal/language/error-handling/resources.md) and when a borrow expires.

## Build the smallest working path

1. Write a success case and a failing boundary case in FPAS.
2. Implement one operation behind its public unit. Keep representations and platform adapters private.
3. Check all size arithmetic before allocation or indexing. Enforce limits during processing.
4. Add a second consumer or independent fixture to check the contract.
5. Reuse an existing helper or migrate its callers. Remove duplicate private code after regression checks pass.
6. If a compiler rule changes, use the [compiler source map](../../pascal/program-structure/build/compiler-source.md).
   Resolve it in the shared semantic driver and pass checked decisions to lowering.
   Compare fresh and cached diagnostics from check and build. Include a successful native program.

## Test matrix

| Area | Cases | Evidence |
| --- | --- | --- |
| Value operations | Empty, minimum, maximum, exact limit, one past the limit, invalid combinations | Exact result or error variant and unchanged input where promised |
| Streams | Every split of short fixtures, empty chunks, one-byte output, early stop and truncated input | Same result and error offset as a single input. Each step advances or reports what it needs. |
| Formats | Independent valid and invalid fixtures, writer output read by another implementation | Record fixture origin, revision, license and expected values. Check semantic equality where encodings differ. |
| Resources | Failure after each acquisition, repeated open and close, pending I/O, cancellation and early return | Compare handle, task and temporary file counts before and after each run. |
| Concurrency | Force both orders around completion, cancellation and timeout | Use explicit synchronization. Reserve a real timeout for a stalled test. |
| Platforms | Native Windows and native Linux or WSL on its Linux filesystem | Record each result separately. A skipped case remains open. |

Use [FPAS tests](../../pascal/program-structure/cli/testing.md) under `tests/fpas/`.
Put process, host and interoperability checks in `tests/native/`.
Use local peers and synthetic data. Keep temporary output under `.temp-data/`.
Store only small, reproducible fixtures with the tests. Keep secrets and machine paths out of reports.

## Measure and publish

- [ ] Select small, typical and stress inputs before measuring. Retain the same fixture and build settings for each comparison.
- [ ] Use the [benchmark runner](../../pascal/program-structure/cli/benchmarks.md) and release executables.
      Report compiler time, execution time, peak memory and allocation counts separately where relevant.
- [ ] Record sample counts, units, target, spread and raw observations. Investigate regressions against the recorded baseline.
- [ ] Update public exports, the namespace catalogue, the handbook and agent guidance with the implemented behavior.
- [ ] Document public declarations and link sources and owning pages in both directions. Check examples with the published SDK.
- [ ] Format changed FPAS files and verify formatting. Check the workspace and run focused tests.
- [ ] At phase completion, follow the [bootstrap guide](../../pascal/program-structure/build/bootstrap.md).
      Run `.\build.ps1 test --all` on Windows and `./build.sh test --all` on Linux.
- [ ] Record the delivered API, tested targets, evidence and remaining limits in the phase document.
