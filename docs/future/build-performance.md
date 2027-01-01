# Build performance

The target is to reduce the time from an edit to a passing regression test by a factor of ten.
Measure [SDK commands](../pascal/program-structure/build/sdk-driver.md), individual compiler invocations and the resulting program separately.
A result for one workload applies only to that workload.

## Command budgets

Time each command from process start through exit, including publication.
Use a release host built from the same sources on each platform.
Run Windows tools on the Windows filesystem and Linux tools on the Linux filesystem in WSL.

| Scenario | Target |
| --- | ---: |
| Unchanged `fpas sdk build` | < 0.5 s |
| Private compiler edit and `fpas sdk build` with a warm cache | < 3 s |
| Same edit and `fpas sdk test` with a warm cache | < 10 s |
| Standard library leaf edit and `fpas sdk test` | < 5 s |
| Body-only runtime edit and focused test | < 10 s |
| Repeat verified `fpas sdk dist` | < 5 s |
| `fpas sdk dist` after a private compiler edit | ≤ 180 s |
| [Clean bootstrap](bootstrap-performance.md) | < 120 s |

Keep the first edit after bootstrap separate from edits with a populated development cache.
For the first edit, change a private CLI description and check that help shows the new text.
The target for the edit and the eight CLI tests is under four seconds on each host.
Record the tests selected by the [SDK driver](../pascal/program-structure/build/sdk-driver.md).
A run without affected tests measures only change detection and SDK preparation.

## Runtime edits

If a change in `src/fpas/runtime/` preserves runtime entry signatures and object layout, development does not need Stage 1.
When ABI contracts match, let [development builds](../pascal/program-structure/build/sdk-driver.md#development-build) rebuild the affected `.fpar` archive with the saved host compiler.
Keep the [`fpas sdk test`](../pascal/program-structure/build/sdk-driver.md#test-selection) baseline valid across body-only runtime edits so focused and affected tests run first.
Also support rebuilding cross-target `.fpar` archives individually so a single-target runtime fix skips unrelated target archives.
Reserve a full [bootstrap](bootstrap-performance.md) and [C11 snapshot](../pascal/program-structure/build/snapshot.md#generate-a-snapshot) regeneration for ABI changes and final release verification.

## Compiler builds

Use the [compiler edit benchmark](../pascal/program-structure/cli/benchmarks.md#compiler-edit-benchmark) with `--runs 3` or more.
Run it without other builds or tests. Keep the CPU settings, compiler options and cache capacity fixed.
Record the median, range, units checked and reused, and routines reused.
The timing runs disable progress reporting. A separate JSONL run gives the phase breakdown.

| Scenario | Workload | Target |
| --- | --- | ---: |
| C0 | Empty project cache | < 8 s |
| W0 | Same inputs, missing executable | < 2 s |
| W1 | Private edit, few importers | < 2 s |
| W2 | Private edit, many importers | < 2 s |
| W3 | New public routine, few importers | < 4 s for `gui-gallery` |

W0 can restore a verified executable from the [build cache](../pascal/program-structure/cli/cache.md).
For W1 through W3, separate source reads and validation from object loading, relocation and executable writes.
Measure whether restoring fewer symbols and decoding fewer [link manifests](../pascal/program-structure/build/unit-objects.md) reduces time after a local change.
Count specializations reused in both serial and parallel builds.
Measure the cost of initial analysis, lowering and code generation in C0.

## Memory and runtime

Use [compiler profiling](../pascal/program-structure/cli/profiling.md#profile-the-compiler) in separate runs.
Record managed allocation count and bytes, native allocations, peak heap, peak resident memory and ARC time.
Sort by `settles` to locate operations that trigger local ARC work. Check the source lines and the corresponding routines.
The C0 target is at least 30% fewer managed allocations and at least 30% less ARC time.
A reduction in allocated bytes alone does not establish a reduction in peak memory.

Use the [benchmark runner](../pascal/program-structure/cli/benchmarks.md) to compare Release executables on identical input.
Check the checksum before comparing paired times.
The [native benchmark tests](../../tests/native/benchmarks/benchmarks.fpas) cover binary reads and filtered log calls.
The [nested update test](../../tests/native/profile/nested_updates.fpas) checks that shared records keep their previous values.

## Verification

- Exercise cache hits, disabled caches, deleted targets, malformed entries and changes to imported interfaces.
- Keep diagnostic codes and source locations consistent across `check`, `build` and cached checks.
- Run `fpas sdk test --all` on both hosts. Check the [release byte comparisons](../pascal/program-structure/build/distribution.md#verification) and test the extracted SDK outside the checkout.
- [Regenerate the C11 snapshots](../pascal/program-structure/build/snapshot.md#generate-a-snapshot) with the resulting compilers. Compare all generated files byte for byte.
