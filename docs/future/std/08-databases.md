# Phase 8. Database access

Provide a local SQLite database client through `Std.Db.Sqlite` under `Std.Db`.
Keep the SQL dialect, parameter names and provider errors explicit.
Exclude an object mapper, schema migrations and connection pooling from this phase.

## 8.1. Choose the integration path

| Unit | First investigation | Evidence before adopting a dependency |
| --- | --- | --- |
| `Std.Db.Sqlite` | Inventory SQLite APIs and versions available on each native target. Check [C imports](../../pascal/language/functions/c-imports.md) and [C types](../../pascal/std/interop-c.md). | Open a memory database, bind text and bytes with explicit lengths, step a statement, interrupt work and close all handles. |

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
   Document SQLite's conversions. Keep null, empty text and empty bytes distinct.
4. Expose column count, names and ordinal access. Reject ambiguous name lookup and out-of-range conversions.
   Limit rows, field bytes and total copied bytes. Stop or drain the underlying operation on early return.
5. Commit explicitly. Roll back unfinished transactions on scope exit.
   Report an unknown outcome when the connection fails during commit. Never repeat a write automatically.
6. Classify connection, statement, constraint, timeout and cancellation failures.
   Keep SQLite error codes available. Exclude parameter values and row contents from diagnostics.

## 8.3. Std.Db.Sqlite

- Open memory, read-only and create-or-open databases with explicit path handling.
  Define lock wait limits, transaction mode and foreign key enforcement for each connection.
- Prepare one statement, bind parameters, step through rows and finalize on all exits.
  Reject unexpected trailing statements. Clear bindings before reuse.
- Exercise explicit commit, rollback, constraint failure and two writers competing for the same file.
  Bound waiting and test cancellation during a blocked statement.
- Close and reopen a temporary database. Check committed rows and the absence of rolled-back rows.
  Verify that a failed statement leaves no lock that prevents a second connection from writing.

## 8.4. Verification

Use [phase 7](07-testing.md) to inject partial reads, failed writes, delayed steps and interruptions around commit.
Test against temporary SQLite files with synthetic records.

| Case | Expected observation |
| --- | --- |
| Empty, null, quoted text, Unicode and binary zero bytes | Exact round trip for supported types. Invalid values return an explicit error. |
| Writer contention on a temporary file | Bounded wait behavior under lock contention. A failed statement releases locks so the other connection can write. |
| Constraint failure in a transaction | Rollback restores the expected rows. The next valid command succeeds on a usable connection. |
| Cancellation during row consumption | Finalize the statement and leave the connection reusable or closed cleanly. |
| Repeated failed opens and early exits | No growth in statement, file or task counts. |

Measure connection setup, repeated prepared commands, transaction batches and streaming reads separately.
Complete the [shared checklist](verification.md) for `Std.Db.Sqlite` and update the [plan index](README.md).

## Delivered status

Implemented and verified natively on `windows-x86_64` and `linux-x86_64` (WSL2 Ubuntu).
Phase 8 delivers [`Std.Db.Sqlite`](../../pascal/std/db/sqlite.md) with four private sub-units (`Errors`, `Native`, `Values`, `Session`).

- **Connection and safety**: Supports `Memory`, `ReadOnly`, `ReadWrite`, and `CreateOrOpen` modes with `SQLITE_OPEN_FULLMUTEX`, `BusyTimeoutMs`, `PRAGMA foreign_keys`, optional `journal_mode`, and single-active-operation enforcement (`ErrorKind.Misuse` on overlap).
- **Values and limits**: Binds and reads `Null`, `Bool`, `Integer` (`int64`), finite `Real` (`C.Float64Bits` + `C.ToFloat64`), UTF-8 `Text` (including embedded NUL), and `Bytes`, keeping `Null`, `''`, and `[]` distinct via non-null 1-byte buffers on empty binds and byte-count checks on reads.
  Enforces `MaxRows`, `MaxFieldBytes`, and `MaxTotalBytes`, strict typed getters, and ambiguous/missing column name rejection.
- **Statements, transactions, and interruption**: Rejects empty/comment-only SQL, embedded NUL, and trailing statements; clears bindings before reuse; rolls back unfinished transactions on scope exit; classifies `CommitOutcomeUnknown` on ambiguous commit failures without automatic retry; and provides a thread-safe `InterruptHandle` synchronized with `Connection.Close`.
- **Extended result-code fix**: Masked `PrimaryCode and 255` in `ClassifyCode`, `FromCode`, and `IsAmbiguousCommitCode` ([errors.fpas](../../../src/fpas/std/db/sqlite/errors.fpas)) so extended codes returned after `sqlite3_extended_result_codes(Db, 1)` (such as `2067` `SQLITE_CONSTRAINT_UNIQUE` and `787` `SQLITE_CONSTRAINT_FOREIGNKEY`) classify accurately.
- **No diagnostics leaks**: Error messages exclude credentials, bound parameter values, and row contents.

### Host library inventory

Zero third-party DLLs or shared libraries were added or bundled. `Std.Db.Sqlite.Native` loads host OS SQLite libraries lazily and checks all 34 symbols via `C.Available`.

| Target | Candidate libraries | Verified version | Symbols | Distribution impact |
| --- | --- | --- | --- | --- |
| Windows x86-64 | `winsqlite3.dll`, `sqlite3.dll` | `3.53.4` (`3053004`) | `34/34` present | Built-in OS DLL; unrelated programs do not load SQLite |
| Linux x86-64 (WSL2 Ubuntu) | `libsqlite3.so.0`, `libsqlite3.so` | `3.46.1` (`3046001`) | `34/34` present | Standard OS library; unrelated programs do not load SQLite |

### Test verification

| Target | Command / suite | Result |
| --- | --- | --- |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\std\db-tests.fpasproj` | `14 passed, 0 failed` (includes Phase 7 `Std.Test.Property` fuzzing and `Std.Test.Simulation` commit faults) |
| Windows x86-64 | `bin\fpas.exe test tests\native\native-tests.fpasproj --filter Tests.Native.Db` | `9 passed, 0 failed` (`TwoCompetingWritersTwoProcesses` `1203 ms`, `InterruptActiveQueryAndReuseConnection` `78 ms`, `UnrelatedProgramDoesNotRequireSqlite` `2703 ms`) |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\compiler\unit\compiler-tests.fpasproj --filter docs/pascal/std/db` | `1 passed, 0 failed` (`1047 ms`) |
| Windows x86-64 | `.\build.ps1 test --all` | CTest `8/8` (`15.08 sec`), workspace check `236 s`, `4245 passed, 1 failed` (only expected dev-vs-release `PublishedCompilerReproducesItself` `132406 ms`, zero timeouts) |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/fpas/std/db-tests.fpasproj` | `14 passed, 0 failed` |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/native/native-tests.fpasproj --filter Tests.Native.Db` | `9 passed, 0 failed` (`TwoCompetingWritersTwoProcesses` `1102 ms`, `InterruptActiveQueryAndReuseConnection` `38 ms`, `UnrelatedProgramDoesNotRequireSqlite` `1056 ms`) |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/fpas/compiler/unit/compiler-tests.fpasproj --filter docs/pascal/std/db` | `1 passed, 0 failed` (`1085 ms`) |
| Linux x86-64 (WSL2) | `./build.sh test --all` | CTest `8/8` (`8.25 sec`), workspace check `114 s`, `4262 passed, 1 failed` (only expected dev-vs-release `PublishedCompilerReproducesItself` `135726 ms`, zero timeouts) |

### Benchmarks (`benchmarks/runner/benchmarks.fpasproj -- --only db-sqlite --iterations 3 --warmup 1`)

All 4 cases produced identical total checksums (`589898317`) on Windows (`954.0 KiB` binary) and Linux (`943.1 KiB` binary):

| Case | Win Median | Win CPU | Win RSS | Win Alloc | Linux Median | Linux CPU | Linux RSS | Linux Alloc |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `sqlite-open-close` | `95.963 ms` | `93.750 ms` | `9.0 MiB` | `234.3 KiB` | `8.141 ms` | `7.630 ms` | `5.1 MiB` | `223.6 KiB` |
| `sqlite-prepared-exec` | `18.935 ms` | `15.625 ms` | `11.5 MiB` | `2.9 MiB` | `9.535 ms` | `9.221 ms` | `8.2 MiB` | `2.9 MiB` |
| `sqlite-tx-batch` | `48.269 ms` | `15.625 ms` | `12.4 MiB` | `3.3 MiB` | `10.951 ms` | `10.439 ms` | `8.9 MiB` | `3.3 MiB` |
| `sqlite-stream-read` | `271.255 ms` | `265.625 ms` | `13.1 MiB` | `164.9 MiB` | `262.823 ms` | `262.090 ms` | `9.8 MiB` | `164.9 MiB` |

### Remaining limits

- `sqlite-stream-read` allocates `1,880,886` times (`164.9 MiB`) because every `Row` snapshots owned column names and boxed scalar `result` getters; a reusable cursor view or zero-copy typed step API is future optimization work.
- Interrupting a blocking C `sqlite3_step` call requires running the interrupter on an independent OS thread (`Std.Execution.Threads.Run`), not on a cooperative `Tasks.Run` worker that can wait behind the blocked C call.
- `FP3064` prevents closures from capturing scoped `Connection` resources directly; worker threads open their own connection and send `InterruptHandle` over a mailbox.
- See [language-gaps.md](../language-gaps.md) for scalar `result` boxing and resource-capture constraints.
