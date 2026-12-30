# `Std.Db.Sqlite`

Use `Std.Db.Sqlite` to open and query SQLite 3 databases with typed parameters and owned rows.
Import the unit as `uses Std.Db.Sqlite as Sqlite;`.

## Host libraries

This unit adds zero third-party DLLs to FPAS.
It binds directly to the operating system SQLite 3 library and opens fallback names in order:

| Target | Primary library | Fallback library | Verified version |
| --- | --- | --- | --- |
| Windows x86-64 | `winsqlite3.dll` | `sqlite3.dll` | `3.53.4` (`3053004`) |
| Linux x86-64 | `libsqlite3.so.0` | `libsqlite3.so` | `3.46.1` (`3046001`) |

Call `Sqlite.IsAvailable()` before you open a database when the library can be absent.
`Sqlite.LibraryVersion()` and `Sqlite.LibraryVersionNumber()` return `None` when the library is unavailable.
On unsupported targets, operations return `SqliteError.LibraryUnavailable`.

## Open and configure a connection

Bind every `Connection` with `using const` so scope exit closes the handle.
Connections open with `SQLITE_OPEN_FULLMUTEX` so concurrent `InterruptHandle.Interrupt()` calls stay safe.

| Mode (`OpenMode`) | Behavior |
| --- | --- |
| `Memory` | Open a private in-memory database (`:memory:`). |
| `ReadOnly` | Open an existing file without write access. |
| `ReadWrite` | Open an existing file with read-write access. |
| `CreateOrOpen` | Open a file with read-write access and create it when absent. |

Configure defaults with `OpenOptions`:

| Field | Default | Meaning |
| --- | --- | --- |
| `BusyTimeoutMs` | `5000` | Wait time in milliseconds before SQLite returns `ErrorKind.Timeout`. Must be non-negative. |
| `ForeignKeys` | `true` | Run `PRAGMA foreign_keys = ON` or `OFF` after open. |
| `DefaultTransactionMode` | `Immediate` | Mode used by `BeginTransaction` and `WithTransaction`. |
| `Journal` | `Default` | Optional journal mode (`Wal`, `Delete`, `Memory`) applied to writable file connections. |
| `DefaultLimits` | `QueryLimits()` | Default row and payload bounds enforced on queries. |

Paths for file modes must be non-empty and must not contain `#0`.

## Values and nullability

SQLite stores booleans as integer `0` or `1`.
`Std.Db.Sqlite` keeps SQL `NULL`, empty text `''`, and empty bytes `[]` distinct.

- `Value.Null` binds SQL `NULL`.
- `Value.Text('')` passes a non-null buffer with length `0` and reads back as `Value.Text('')`.
- `Value.Bytes([])` passes a non-null buffer with length `0` and reads back as `Value.Bytes([])`.
- Embedded NUL bytes in `Value.Text` round-trip through exact UTF-8 byte lengths.

| `Row` getter | Accepted `Value` variants | Failure behavior |
| --- | --- | --- |
| `IsNull` / `IsNullByName` | Any | Fails only on bad index or missing/duplicate column name. |
| `GetInt64` / `GetInt64ByName` | `Integer` | Rejects `Null`, `Bool`, `Real`, `Text`, and `Bytes`. |
| `GetInt32` / `GetInt32ByName` | `Integer` in `-2147483648..2147483647` | Returns `ErrorKind.Limit` outside `int32` range. |
| `GetBool` / `GetBoolByName` | `Bool`, or `Integer` `0` or `1` | Rejects all other integers and types. |
| `GetFloat64` / `GetFloat64ByName` | `Real`, or `Integer` | Rejects `Null`, `Bool`, `Text`, and `Bytes`. |
| `GetText` / `GetTextByName` | `Text` | Rejects `Null`, numbers, `Bool`, and `Bytes`. |
| `GetBytes` / `GetBytesByName` | `Bytes` | Rejects `Null`, numbers, `Bool`, and `Text`. |

Named row lookups reject missing column names and ambiguous duplicate column names.
All rows and values are owned FPAS copies with no borrowed C pointers.
Invalid UTF-8 text and non-finite `float64` values from SQLite return `ErrorKind.Statement`.

## Parameters and statement safety

Use positional parameters (`?`) with `array of Value`.
Use named parameters with `array of NamedParam`. Include the SQLite prefix (`:name`, `@name`, or `$name`).

- Positional calls require the exact parameter count reported by SQLite.
- Named calls reject empty names, names containing `#0`, unknown names, duplicates, and missing parameters.
- `PrepareOne` rejects embedded `#0`, empty or comment-only SQL, unterminated block comments, and trailing statements.
- A single trailing `;` followed only by whitespace or SQL comments is allowed.

## Query limits

`QueryLimits` protects memory usage on every query call:

| Field | Default | Enforced rule |
| --- | --- | --- |
| `MaxRows` | `100000` | Reject queries returning more rows with `ErrorKind.Limit`. |
| `MaxFieldBytes` | `16777216` | Reject any text or blob column above this byte count. |
| `MaxTotalBytes` | `67108864` | Reject a query whose combined text and blob payload exceeds this byte count. |

All three fields must be non-negative.

## Ownership, concurrency, and transactions

Only one active operation can run on a connection at a time.
Overlapping calls—such as querying `Conn` inside a `QueryEach` callback or while a `Statement` is open—return `ErrorKind.Misuse`.

- Use `WithStatement` to prepare, run, and finalize a statement in one scope.
- Call `Prepare` with `using const` inside the lifetime of its parent `Connection`.
- Prepared statement calls reset and clear bindings after execution or early exit.
- Use `WithTransaction` or `WithTransactionMode` to scope transactions.
- `WithTransaction` commits automatically when the callback returns `Ok` and leaves the transaction unfinished.
- `WithTransaction` rolls back automatically when the callback returns `Error`.
- `Transaction` rolls back automatically on scope exit if neither `Commit` nor `Rollback` succeeded.
- If SQLite keeps a transaction open after a failed commit, `IsFinished()` returns false.
  Call `Rollback()` or leave the scope to release the transaction. This also applies to a deferred foreign key violation.
- Ambiguous commit failures (busy, locked, interrupt, abort, I/O, full, corrupt, protocol) return `SqliteError.CommitOutcomeUnknown`.
- Never retry a transaction automatically after `CommitOutcomeUnknown`.
- Call `Conn.GetInterruptHandle()` to obtain a thread-safe `InterruptHandle`.
- `Connection.Close` blocks briefly until any in-flight `Interrupt()` call exits, preventing use-after-free.

## Error handling and security

`SqliteError` reports `LibraryUnavailable`, `Failed(Kind, PrimaryCode, ExtendedCode, Message)`, or `CommitOutcomeUnknown(PrimaryCode, ExtendedCode, Message)`.
`ErrorKind` groups SQLite codes into `Connection`, `Authentication`, `Statement`, `Constraint`, `Timeout`, `Cancelled`, `Transport`, `Limit`, and `Misuse`.
Error messages must not include credentials, bound parameter values, or row values.

## Example

This program opens an in-memory database, inserts two rows with typed parameters, queries them, and prints the result.

```pascal run
program SqliteDemo;

uses Std.Console as Console;
uses Std.Db.Sqlite as Sqlite;

begin
  using const Conn: Sqlite.Connection := Sqlite.OpenMemory().Unwrap();
  discard Conn.Execute(
    'CREATE TABLE items (id INTEGER PRIMARY KEY, label TEXT NOT NULL, flag INTEGER NOT NULL);',
    []
  ).Unwrap();

  discard Sqlite.WithTransaction(
    Conn,
    function(Tx: Sqlite.Transaction): result of (int64, Sqlite.SqliteError) begin
      discard Tx;
      discard try Conn.Execute(
        'INSERT INTO items (id, label, flag) VALUES (?, ?, ?);',
        [Sqlite.Value.Integer(1), Sqlite.Value.Text(''), Sqlite.Value.Bool(true)]
      );
      discard try Conn.ExecuteNamed(
        'INSERT INTO items (id, label, flag) VALUES (:id, :label, :flag);',
        [
          Sqlite.NamedParam(Name := ':id', Item := Sqlite.Value.Integer(2)),
          Sqlite.NamedParam(Name := ':label', Item := Sqlite.Value.Text('ready')),
          Sqlite.NamedParam(Name := ':flag', Item := Sqlite.Value.Bool(false))
        ]
      );
      return Ok(2);
    end function
  ).Unwrap();

  const Rows: Sqlite.RowSet := Conn.QueryAll(
    'SELECT id, label, flag FROM items ORDER BY id;',
    []
  ).Unwrap();
  const First: Sqlite.Row := Rows.Rows[0];
  const Second: Sqlite.Row := Rows.Rows[1];
  Console.WriteLn(
    $"count={Rows.Rows.Length()} first_null={First.IsNull(1).Unwrap()} second={Second.GetTextByName('label').Unwrap()}"
  );
end;

end program;

```

```text stdout
count=2 first_null=false second=ready
```

## Sources and tests

- [Std.Db.Sqlite](../../../../src/fpas/std/db/sqlite.fpas)
- [Std.Db.Sqlite.Errors](../../../../src/fpas/std/db/sqlite/errors.fpas)
- [Std.Db.Sqlite.Native](../../../../src/fpas/std/db/sqlite/native.fpas)
- [Std.Db.Sqlite.Values](../../../../src/fpas/std/db/sqlite/values.fpas)
- [Std.Db.Sqlite.Session](../../../../src/fpas/std/db/sqlite/session.fpas)
- [Unit tests](../../../../tests/fpas/std/db/sqlite.fpas)
- [Simulated journal and commit failures](../../../../tests/fpas/std/db/simulation.fpas)
- [Native tests](../../../../tests/native/db/sqlite.fpas)
