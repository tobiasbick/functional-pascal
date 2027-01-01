# Phase 8. Databases and persistence

Use [streams](03-streams.md) for large values, [serialization](05-serialization.md) for explicit mappings,
[network services](06-network.md) for transport and [provider operations](07-crypto.md) for authentication.
Keep one unit per database under `Std.Db`.

## 8.1. Reduce SQLite row allocations

[SQLite](../../pascal/std/db/sqlite.md) already supports typed parameters, owned rows, streamed queries and transactions.
Start with the `sqlite-stream-read` baseline from [phase 1](01-resources.md).

1. Measure statement setup, column lookup, text conversion, blob copies and row allocation separately.
   Compare index and name access on narrow rows, wide rows and large values.
2. Cache column metadata for the active statement. Preserve duplicate-name and range errors.
   Measure before changing row ownership.
3. Prototype a scoped row visitor if copies dominate. Define row validity through the callback return.
   Allow an explicit owned copy for retention. Reject escaping references and use after statement reset.
4. Keep owned rows if the compiler cannot enforce the borrow. Document the result and the remaining allocation cost.
   Test cancellation, early return, callback failure and reuse of the statement.

## 8.2. Add PostgreSQL

- Compare a native protocol implementation over existing sockets and TLS with a client library binding.
  Record maintenance cost, platform coverage, authentication support and distribution requirements.
  Apply the DLL approval rule before adding a dependency.
- Define connection options with separate host, database, user, credential source and deadline.
  Keep credentials out of formatted options. Expose connection and server errors separately.
- Establish a session, negotiate supported capabilities and verify the peer through the configured transport.
  Define the supported authentication profiles and fail explicitly on an unsupported request.
- Implement parameter binding, prepared statements, command completion and incremental row reads.
  Start with null, booleans, integers, finite floats, text and bytes. Follow with exact decimals, UUIDs and temporal values.
  Report a column index and source type for unsupported conversions.
- Add transactions, savepoints and cancellation. After interruption, restore a known protocol state or dispose of the connection.
  Distinguish a confirmed rollback from a lost connection with an unknown commit outcome.

## 8.3. Bound connection pools

1. Define a scoped lease with a maximum connection count, bounded waiters, acquisition deadline and idle expiry.
   Use one active borrower per connection. Never hold a pool lock while connecting or executing user code.
2. On return, close outstanding results, roll back open work and reset session state.
   Remove a connection if reset fails. Wake waiters after both successful return and disposal.
3. Stop new leases on shutdown. Wake queued callers and drain active leases within a deadline.
   Test cancellation racing with lease assignment and a borrower that exits early.
4. Share scheduling logic only where both drivers have the same behavior. Keep backend-specific settings explicit.

## 8.4. Apply migrations

Use ordered identifiers, content checksums and a database-local history table.
Reject duplicate identifiers and modified applied migrations before execution.
Serialize competing migrators with a database-specific lock. Record completion in the same transaction where supported.
For nontransactional operations, record an interrupted state and require an explicit recovery decision.
Keep SQL generation and object-relational mapping outside this layer.

## Acceptance

- Run SQLite tests locally and PostgreSQL tests against an isolated disposable database.
  Record server and provider versions. Keep ordinary unit tests independent of a running database.
- Import the phase 4 CSV fixture into both databases. Compare row order with an explicit sort key and compare typed values.
  Cancel halfway and corrupt the final checksum in separate runs. Verify rollback and connection state.
- Race two migrators, interrupt a migration and reopen the database. Verify history and recovery behavior.
- Measure allocations per row, throughput, peak memory, pool wait times and open handles after shutdown.

[Roadmap](README.md) · [Verification](verification.md)
