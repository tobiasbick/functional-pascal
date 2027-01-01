# Phase 1. Resource ownership and recovery

Steps 1.1 through 1.4 passed [full SDK verification](#sdk-verification) on Windows x86-64 and Linux x86-64 under WSL2.

## 1.1. Preserve owned results during error conversion

The [transfer rule](../../pascal/language/error-handling/resources.md#transfer-a-successful-result) uses an unguarded success arm and a final return.
The [compiler tests](../../../tests/fpas/compiler/conformance/language/ownedresults.fpas) cover clean and cached checks, rejected copies, early exits and postconditions.

## 1.2. Open each log destination once

[File logging](../../pascal/std/diagnostics/log.md) initializes the channel before returning the session.
The [file probe](../../../tests/native/io/logopenprobe.fpas) checks one successful open for append, creation and truncation.
It replaces the path before the session receives the writer.

## 1.3. Recover shared memory after a peer exits

[Generation replacement](../../pascal/std/memory/shared.md#replace-a-generation) closes the old channel and preserves the previous turn for the winning peer.
The application selects a new name and coordinates acknowledgement. Neither tested host infers termination from a timeout.
The [process tests](../../../tests/native/memory/recovery.fpas) cover both exits, delayed peers, competing recovery and a second failure.
FreeBSD behavior remains unverified.

## 1.4. Establish the remaining baselines

The [measurement record](01-baselines.md) includes the Release settings, fixture sizes, checksums and limits.

| Result | Follow-up |
| --- | --- |
| [Callback copies](01-baselines.md#callback-copies) | [Phase 2](02-functional.md) |
| [JSON generator exclusions and schema validation](01-baselines.md#json-codec-and-schema-boundaries) | [Phase 5](05-serialization.md) |
| [Owned row allocations](01-baselines.md#owned-sqlite-rows) | [Phase 8](08-databases.md) |
| [Integer products and the directory warning](01-baselines.md#large-products-and-math-layout), [paired shrinking](01-baselines.md#paired-shrinking) | [Phase 10](10-algorithms.md) |

## Acceptance

- Each acquired handle has one release. Clean and cached compiler checks agree on legal and illegal transfers.
- Logging does not probe and reopen a successful destination. Test append and truncate under concurrent path changes.
- A stopped peer cannot cause partial delivery. A live slow peer retains its turn until completion or explicit session closure.
- Record recovery behavior and unresolved host limits for each native target.

## SDK verification

Both hosts checked all 118 workspace projects and ran `fpas sdk test --all` on the [measured revision](01-baselines.md).
The SDK driver checked Stage 1 and built the native test libraries before running the workspace tests.

| Target | Passed | Failed | Cases unique to this run |
| --- | ---: | ---: | ---: |
| Windows x86-64 | 4,278 | 0 | 12 |
| Linux x86-64 on WSL2 | 4,295 | 0 | 29 |

The logs share 4,266 case names and contain no skip entries.
The remaining cases include Windows PE and wide string checks, Linux terminal checks and TLS tests.
These results cover the two SDK targets. They exclude physical device validation, FreeBSD and WebAssembly.
The separate [library lint findings](../std-gap.md#performance-and-maintenance) remain open.

[Roadmap](README.md) · [Verification](verification.md)
