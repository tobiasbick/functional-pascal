# Verification for the standard library roadmap

Apply these checks during implementation of the [eleven phases](README.md).
This page describes future work. It records no test results.

## Before a change

1. Identify a caller, the public unit, its direct dependencies and the smallest failing or missing behavior.
2. Read the [namespace policy](../../specs/std-namespaces.md) and check the [manifest](../../../src/fpas/std/core.fpasproj).
   Record whether a private helper, an existing unit or a new public unit owns the behavior.
3. Define inputs, return values, expected errors, limits, cancellation points and resource lifetimes.
   Identify which work can run in a pure function. Keep environment and clock access explicit.
4. Collect a baseline from the same input and build settings as the proposed change.
   Use a simple reference implementation in the tests when no public operation exists.

## Test layers

| Layer | Evidence to collect |
| --- | --- |
| FPAS unit | Examples, exact boundary values, malformed inputs and expected errors in [standard library tests](../../../tests/fpas/std/) |
| Property | Seed, generator version, bounded input, invariant and replay recording from [property tests](../../pascal/std/test/property.md) |
| Integration | A normal completion, early return, cancellation and injected failure for each resource boundary |
| Native | Separate processes, system handles, permissions, interrupted I/O and cleanup in [native tests](../../../tests/native/) |
| Interoperability | A fixture from an independent implementation and output accepted by an independent reader. Record format version and fixture license. |
| Publication | A consumer outside the checkout imports each new export from the published SDK and reads its offline documentation |

Use FPAS for fixtures and test drivers. Keep scratch data under the ignored `.temp-data/` directory.
Use generated identities, local peers and synthetic inputs. Exclude credentials, host identifiers and personal data from fixtures and reports.
Keep ordinary test runs offline. Run database, provider and physical device checks explicitly when available.

## Compiler and resource checks

- For a compiler rule, add matching clean and cached `check` and `build` failures plus a successful build.
  Check diagnostic code and source location. Keep language diagnostics in the shared parser and semantic driver.
- For a bootstrap change, follow the [snapshot procedure](../../pascal/program-structure/build/snapshot.md) on each host.
  Verify that Stage 1 builds the native runtime and compiler. Never edit generated C.
- Count acquisitions, transfers and releases on each exit path. Include a callback that stops early and a cleanup operation that fails.
  Check the original failure and any separate cleanup diagnostic.
- Exercise byte readers with one-byte chunks, all split positions for short fixtures, truncated endings and a slow consumer.
  Check the limit immediately below, at and above each boundary.

## Performance and platform matrix

Use the [benchmark runner](../../pascal/program-structure/cli/benchmarks.md) with Release builds.
Alternate baseline and candidate runs with identical inputs. Record sample counts, median time, variation, allocations and peak memory.
Measure compiler time and memory separately from program execution. Repeat inconclusive comparisons before selecting a faster path.
For bounded streaming, increase input size at a fixed buffer limit and measure live memory separately from total allocation volume.

Run native checks on Windows x86-64 and Linux x86-64. In WSL, use Linux tools and a Linux filesystem checkout.
Use [WebAssembly targets](../wasm-gaps.md) for applicable pure operations. Record unavailable host capabilities explicitly.
Distinguish a simulated pass, a physical device pass, a failure and an untested target.

## Completion record

1. Format changed FPAS sources and verify them with `fpas fmt --check`. Check the workspace with `fpas check fpas.workspace`.
2. Run focused projects, then use the [SDK driver](../../pascal/program-structure/build/sdk-driver.md) to build and test the published SDK.
   Run `fpas sdk test --all` on both native hosts before closing a phase.
3. Update exports, the namespace catalogue, contracts, source links, handbook examples and offline lookup together.
   Run the [documentation checks](../../pascal/program-structure/build/documentation-examples.md) for changed examples.
4. Record the revision, target, fixture version, test counts, measured limits, unresolved failures and skipped checks.
   Link each remaining gap to its owning page. Leave unverified acceptance items open.
