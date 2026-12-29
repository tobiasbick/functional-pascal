# Std.Encoding.Toml

`Std.Encoding.Toml` reads and writes UTF-8 TOML 1.0 documents using an arena-indexed tree.
Import the facade unit with an alias such as `uses Std.Encoding.Toml as Toml;`.

## Read and write documents

Call `Parse(Bytes)` to read UTF-8 bytes with default limits.
Call `Read(Bytes, Options)` to supply custom resource limits.
Call `Write(Doc, Options)` to emit deterministic UTF-8 TOML 1.0 bytes.

Value round-trips preserve TOML types and values, including integer versus float tags and all four date/time kinds.
`Write` does not preserve comments or original whitespace.

## Data model

Every node in `TomlDocument.Nodes` is a `TomlNode` with `Offset` (0-based byte offset), `Line` (1-based), `Column` (1-based scalar column), and `Value`.
Use `Doc.GetNode(Index)` and `Doc.NodeCount()` to inspect the arena.
Use `Field(Doc, Index, Key)` and `Item(Doc, Index, Element)` for bounds-checked lookups that return `None` when missing or mismatched.

`TomlFloat` represents `Finite(Value: float64)`, `PosInf`, `NegInf`, and `NaN` separately because FPAS `float64` values are finite only.
`TomlValue` distinguishes ten kinds:

- `StringValue(Text: string)`
- `IntValue(Number: int64)`
- `FloatValue(Number: TomlFloat)`
- `BoolValue(Flag: boolean)`
- `LocalDateValue(Value: Calendar.Date)`
- `LocalTimeValue(Value: Calendar.TimeOfDay)`
- `LocalDateTimeValue(Value: Calendar.LocalDateTime)`
- `OffsetDateTimeValue(Value: Zones.OffsetDateTime)`
- `ArrayValue(Items: array of int64)`
- `TableValue(Keys: array of string; Values: array of int64)`

## Supported TOML 1.0 behavior and limits

- **Strings:** Basic `"..."`, multiline basic `"""..."""`, literal `'...'`, and multiline literal `'''...'''`. Multiline forms trim an immediately following newline and allow four or five quotes before close. Multiline basic strings support line-ending backslashes. CRLF line endings inside multiline strings normalize to LF.
- **Escapes:** `\b`, `\t`, `\n`, `\f`, `\r`, `\"`, `\\`, `\uXXXX`, and `\UXXXXXXXX`. Surrogates and values above `U+10FFFF` fail with `OutOfRange`.
- **Integers:** Decimal with optional `+` or `-` (no leading zeros except `0`), plus `0x`, `0o`, and `0b` without signs. Single underscores must sit between digits. Bounds are checked for `int64` (`-9223372036854775808` through `9223372036854775807`).
- **Floats:** Decimal with `.` and/or `e`/`E`, plus `inf`, `+inf`, `-inf`, `nan`, `+nan`, and `-nan`. Out-of-range finite floats (overflow or nonzero underflow) fail with `OutOfRange`.
- **Dates and times:** All four kinds remain distinct. Both `T`/`t` and a single space separate date and time. UTC offsets preserve `Z`, `-00:00` (`Offset = None`), `+HH:MM`, and `-HH:MM`.
  - Supported years are `0001..9999` (matching `Std.Time.Calendar`).
  - Fractional seconds accept one to nine digits; ten or more digits fail with `OutOfRange`.
- **Tables and conflicts:** One definition table tracks `ImplicitTable`, `ExplicitTable`, `DottedTable`, `InlineTable`, `ArrayOfTables`, `StaticArray`, and `Scalar` provenance. Duplicate keys, duplicate explicit tables, scalar/table mismatches, inline table extensions, dotted keys after explicit tables, explicit tables after dotted keys, and static-array/`[[array]]` mismatches fail at the second declaration.
- **Encoding:** Invalid UTF-8, bare CR not followed by LF, unescaped control characters, missing newlines between entries, and trailing junk fail cleanly.
- **Writer:** Detects reference cycles, validates document indices, quotes unsafe keys, emits scalar and static-array entries before `[table]` and `[[array.of.tables]]` sections, keeps whole finite floats marked with `.0`, and emits `inf`, `-inf`, and `nan`.

## Resource limits

`Limits` enforces strictly positive budgets before decoding, expanding, or allocating:

- `MaxInputBytes` (default `16777216`)
- `MaxDepth` (default `64`)
- `MaxNodes` (default `262144`)
- `MaxStringBytes` (default `4194304`)
- `MaxEntries` (default `131072`)
- `MaxOutputBytes` (default `16777216`)

`DefaultLimits()`, `DefaultReadOptions()`, and `DefaultWriteOptions()` return these defaults.

## Errors

`TomlError` is an `error` type with variants `InvalidUtf8`, `Syntax`, `Duplicate`, `Conflict`, `OutOfRange`, `LimitExceeded`, `Cycle`, and `InvalidDocument`.
Each variant carries `Offset` (0-based), `Line` (1-based), `Column` (1-based), `Path`, and `Message`.
Use `ErrorOffset`, `ErrorLine`, `ErrorColumn`, `ErrorPath`, and `ErrorMessage` to read fields from any variant.

## Source and tests

- [Facade unit](../../../../src/fpas/std/encoding/toml.fpas)
- [Date and time helpers](../../../../src/fpas/std/encoding/toml/datetime.fpas)
- [Lexer and error model](../../../../src/fpas/std/encoding/toml/lexer.fpas)
- [Parser and definition table](../../../../src/fpas/std/encoding/toml/parser.fpas)
- [Deterministic writer](../../../../src/fpas/std/encoding/toml/writer.fpas)
- [Unit tests](../../../../tests/fpas/std/encoding/toml.fpas)
