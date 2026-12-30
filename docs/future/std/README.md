# Standard library development plan

This proposal covers eight phases. All work is open.
The [handbook](../../pascal/std/README.md) describes the available API.
The names below are proposals. They do not reserve names or authorize implementation.

## Work order

Complete the phases in order. Within a phase, deliver one working capability at a time.
Apply the [verification checklist](verification.md) to each delivery.

| Phase | Deliverable | Evidence for completion |
| --- | --- | --- |
| 1. [Binary data and identifiers](01-binary.md) | Byte cursors, Hex, Base32 and UUIDs | WAV, gzip and PNG use the same checked integer operations. Independent vectors pass. |
| 2. [Diagnostics](02-diagnostics.md) | Structured logs, trace spans and paired benchmarks | Concurrent events retain their context. A benchmark report reproduces every comparison from raw samples. |
| 3. [Data formats](03-formats.md) | CSV, XML, YAML, TOML and automatic JSON conversion for records | Each format passes its declared profile. A record change updates its codec through a clean and a cached build. |
| 4. [Compression and archives](04-archives.md) | Raw DEFLATE, zlib, Zstandard, ZIP and TAR | Independent tools exchange streams and archives. Extraction stays within its destination and resource limits. |
| 5. [Exact arithmetic](05-arithmetic.md) | Arbitrary-precision integers and fractions | Values beyond 128 bits pass independent checks. Conversion to bounded types reports overflow. |
| 6. [System services](06-system.md) | Mapped files, shared memory, user directories and synchronization | Two processes exchange data. Cancellation and shutdown release every waiter and handle. |
| 7. [Testing](07-testing.md) | Generated cases, shrinking, replay and deterministic simulation | A reduced failure reproduces from a saved recording on both targets. |
| 8. [Databases](08-databases.md) | SQLite database client | The SQLite driver passes its transaction, binding, interruption and recovery tests against real temporary databases. |

## Dependencies

| Producer | Consumer | Boundary |
| --- | --- | --- |
| 1 | 2, 4, 6, 8 | Use explicit byte order and checked ranges for trace identifiers, headers, shared layouts and messages. |
| 2 | 3 through 8 | Measure costs in benchmarks. Keep logging optional for callers and out of low-level library dependencies. |
| 3 | 7 | Store replay records as versioned JSON. Keep the existing JSON reader usable without generated codecs. |
| 4 | 7 | Use codec boundaries and archive errors as generated test cases. Keep small fixtures uncompressed. |
| 5 | 7 | Check arithmetic identities beyond machine widths and reduce failing operands. |
| 6 | 7, 8 | Test cancellation and resource lifetimes against real host operations and controlled substitutes. |
| 7 | 8 | Reproduce protocol interruptions and partial transfers before running live interoperability tests. |

Earlier phases use fixed fixtures and focused tests from the first delivery.
Phase 7 adds generated coverage to those tests. No earlier phase depends on its runner.
Keep dependencies one-way. For example, the log writer can use the existing JSON writer.
The JSON reader must work without diagnostics.

## Decisions before implementation

1. Compare each proposed unit with the [namespace policy](../../specs/std-namespaces.md) and the [public exports](../../../src/fpas/std/core.fpasproj).
2. Keep the public API in FPAS. Identify missing host operations before extending the runtime.
3. Use the existing language. Obtain explicit approval before changing FPAS syntax.
4. Inventory platform dependencies for compression, system services and database access.
   Obtain explicit approval before adding a third-party DLL. State its source, version, license and purpose.
5. Keep incomplete capabilities open. Record the missing operation, affected target and test that will close the gap.

Start with a bounded read of one unsigned 32-bit value in each byte order.
Use the three consumers in [phase 1](01-binary.md) to check the design before expanding it.

[Future work](../README.md)
