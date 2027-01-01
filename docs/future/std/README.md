# Standard library roadmap

The goal is to let FPAS programs combine standard units without writing adapters for each pair of units.
The first four phases address problems shared by command-line tools, desktop applications and services.
Later phases use these foundations for specific workloads.

Phase 1 is complete on Windows and Linux under WSL2. See the [SDK results](01-resources.md#sdk-verification)
and [baseline measurements](01-baselines.md).
Phase 2 is complete on both hosts. See the [SDK results](02-functional.md#phase-2-verification)
and [snapshot measurements](02-snapshots.md).
Phase 3 is complete on both native hosts. See the [stream verification results](03-streams.md#step-33-verification)
and [gzip measurements](03-streams.md#measure-gzip-decoding).
[Step 4.1](04-text.md#41-consolidate-text-codecs) is complete on both native hosts.
See the [codec verification results](04-text.md#step-41-verification).
[Step 4.2](04-text.md#42-introduce-explicit-locale-data) passed [focused tests](04-text.md#step-42-verification) on both hosts.
See the [locale data measurements](04-text.md#locale-data-cost).
[Step 4.3](04-text.md#43-translate-messages-and-extend-text-search) passed [focused tests and Unicode checks](04-text.md#step-43-verification) on both hosts.
Continue with [step 5.1. Share a checked type description](05-serialization.md#51-share-a-checked-type-description).
Names for proposed units and routines describe design candidates.
Use the [handbook](../../pascal/std/README.md) for supported behavior and the [gap list](../std-gap.md) for known issues.
The [export manifest](../../../src/fpas/std/core.fpasproj) lists source units.
The compiler also provides [process operations](../../pascal/std/process.md) and [atomic cells](../../pascal/std/execution/atomics.md).

## Delivery order

Work in numerical order. The dependency column identifies contracts that the implementation must reuse.
Each phase page gives the work order, failure behavior and acceptance tests.

| Phase | Result for a caller | Required input |
| --- | --- | --- |
| [1. Resource ownership and recovery](01-resources.md) | Open a log once and recover a shared session after a peer exits | Existing ownership rules and baseline measurements |
| [2. Functional operations and collections](02-functional.md) | Transform a lazy sequence and stop at the first expected error | 1 for owned results |
| [3. Streams and compression](03-streams.md) | Process a compressed download with bounded memory | 1 for lifetime rules, 2 for error composition |
| [4. Text and localization](04-text.md) | Import encoded text and display localized values | 3 for incremental input |
| [5. Serialization and archives](05-serialization.md) | Derive a codec and schema from one record model and exchange large archives | 2–4 for traversal, bytes and text |
| [6. Network services](06-network.md) | Serve persistent connections and exchange streaming messages | 3–5 for body streams, names and encoding |
| [7. Cryptography and system providers](07-crypto.md) | Use keys through a reviewed provider with explicit capabilities | 1 and 3 for handles and input limits |
| [8. Databases and persistence](08-databases.md) | Import data into SQLite or PostgreSQL and apply migrations | 3, 5–7 for rows, transport and authentication |
| [9. Host services and diagnostics](09-system.md) | Configure, observe and stop a service | 4–6 for configuration and export |
| [10. Algorithms, caches and testing](10-algorithms.md) | Share graph algorithms, bound caches and replay failures | 2 and 9 for collections and measurements |
| [11. Graphics and audio](11-media.md) | Decode vector and animated images and capture audio | 3–5 and 9 for input, device state and diagnostics |

## Integration milestones

1. **After phase 2**, read a collection snapshot, stop after the first matching items and map a recoverable failure.
   Count callback calls and resource releases.
2. **After phase 4**, read a gzip CSV file from disk and from a loopback HTTP client.
   Decode the text incrementally. Produce the same typed rows from both sources.
3. **After phase 8**, insert those rows in a transaction and stream the query result to a client.
   Cancel the import halfway. Verify rollback and reuse or disposal of each connection.
4. **After phase 11**, replay a synthetic workload with configuration, metrics, cached data and media input.
   Compare the results across hosts. Keep physical device checks separate.

## Scope and decisions

- Follow the [namespace policy](../../specs/std-namespaces.md). Extend an existing owner before adding a unit.
  A reserved name does not authorize an export.
- Keep each dependency one-way. Streams know about bytes. Codecs and network units adapt their own data to streams.
  Higher-level units must not introduce cycles through tests, logging or configuration.
- Use existing FPAS syntax. Obtain explicit approval before a syntax change or a new third-party DLL.
  For a DLL, record its source, version, license and purpose first.
- Keep application frameworks, object-relational mapping, browser engines and provider SDKs outside the standard library.
- For a conditional proposal, record the measurement or feasibility decision on its phase page.
  Mark an unresolved dependency as blocked. Do not count it as delivered.

Use the [verification plan](verification.md) for every phase. Move implemented contracts into their handbook pages.
Update the gap list only when the corresponding tests pass.

[Future work](../README.md)
