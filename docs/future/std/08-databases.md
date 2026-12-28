# Phase 8. Database access

Provide a local SQLite database and a PostgreSQL client.
Use one public unit per database under `Std.Db`. Keep SQL dialects, parameter names and provider errors explicit.
Exclude an object mapper, schema migrations and connection pooling from this phase.

## 8.1. Choose the integration path

| Unit | First investigation | Evidence before adopting a dependency |
| --- | --- | --- |
| `Std.Db.Sqlite` | Inventory SQLite APIs and versions available on each native target. Check [C imports](../../pascal/language/functions/c-imports.md) and [C types](../../pascal/std/interop-c.md). | Open a memory database, bind text and bytes with explicit lengths, step a statement, interrupt work and close all handles. |
| `Std.Db.Postgres` | Evaluate a focused FPAS wire client over [sockets](../../pascal/std/net/sockets.md) and [TLS](../../pascal/std/net/tls.md). Compare a native client dependency if required features are missing. | Establish an authenticated session, execute a parameterized query, recover after an error and shut down within a deadline. |

Record the supported versions, required symbols, target coverage, licensing and distribution cost.
Obtain explicit approval before adding any third-party DLL, including one from another installed application.
If a provider is missing, record the affected target and alternatives. Keep unrelated SDK programs free of a database dependency.

## 8.2. Shared behavior

1. Define ownership from connection to statement, transaction and active rows.
   Prove the design with [scoped resources](../../pascal/language/error-handling/resources.md).
   Use a scoped callback where a child cannot safely outlive its parent.
2. Start with one active operation per connection. Reject overlapping commands and access after completion.
   Copy row values that must survive the next read. Never expose a borrowed native pointer.
3. Bind null, boolean, signed integers, finite real values, UTF-8 text and bytes separately from SQL text.
   Document each provider's conversions. Keep null, empty text and empty bytes distinct.
4. Expose column count, names and ordinal access. Reject ambiguous name lookup and out-of-range conversions.
   Limit rows, field bytes and total copied bytes. Stop or drain the underlying operation on early return.
5. Commit explicitly. Roll back unfinished transactions on scope exit.
   Report an unknown outcome when the connection fails during commit. Never repeat a write automatically.
6. Classify connection, authentication, statement, constraint, timeout, cancellation and transport failures.
   Keep provider codes available. Exclude credentials, parameter values and row contents from diagnostics.

## 8.3. Std.Db.Sqlite

- Open memory, read-only and create-or-open databases with explicit path handling.
  Define lock wait limits, transaction mode and foreign key enforcement for each connection.
- Prepare one statement, bind parameters, step through rows and finalize on all exits.
  Reject unexpected trailing statements. Clear bindings before reuse.
- Exercise explicit commit, rollback, constraint failure and two writers competing for the same file.
  Bound waiting and test cancellation during a blocked statement.
- Close and reopen a temporary database. Check committed rows and the absence of rolled-back rows.
  Verify that a failed statement leaves no lock that prevents a second connection from writing.

## 8.4. Std.Db.Postgres

1. Pin the protocol and supported server versions. Define connection, authentication, query and shutdown states.
   Apply one remaining time budget across connection setup steps.
2. Require authenticated TLS for remote connections. Check the server name and reject an untrusted peer.
   Plan SCRAM-SHA-256 interoperability. Inventory supported authentication facilities and record any missing dependency before implementation.
3. Bound each message before allocation. Use [phase 1](01-binary.md) for network-order fields.
   Handle fragmented messages, notices, parameter status and server errors independently of result rows.
4. Implement parameterized statements and incremental row delivery. Start with a documented set of text conversions.
   Return unsupported type information without a lossy conversion.
5. Track server transaction state. After an error or cancellation, recover to a confirmed command boundary or discard the connection.
   Roll back a failed transaction before reusing its session.

## 8.5. Verification

Use [phase 7](07-testing.md) to inject partial reads, failed writes, delayed responses and disconnects around commit.
Test against a temporary SQLite file and a disposable local PostgreSQL instance with synthetic records.
Keep service tests separate from offline fixtures. Report missing services as skipped and leave interoperability open.

| Case | Expected observation |
| --- | --- |
| Empty, null, quoted text, Unicode and binary zero bytes | Exact round trip for supported types. Invalid provider values return an explicit error. |
| Constraint failure in a transaction | Rollback restores the expected rows. The next valid command succeeds on a usable session. |
| Cancellation during row consumption | Release the cursor and either confirm a reusable connection or discard it. |
| Authentication or certificate failure | Return a classified error without sensitive output or fallback to an insecure session. |
| Repeated failed opens and early exits | No growth in statement, file, socket or task counts. |

Measure connection setup, repeated prepared commands, transaction batches and streaming reads separately.
Complete the [shared checklist](verification.md) for both drivers and update the [plan index](README.md).
