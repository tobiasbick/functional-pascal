# Std.Text.Json.Codec

`Std.Text.Json.Codec` provides runtime helpers for typed JSON encoders and decoders built on
[Std.Text.Json](../json.md) and `Std.Text.Json.Writer`.
Import the unit with `uses Std.Text.Json.Codec as Codec;`.

Use `fpas codec json` to generate typed record codecs that call these helpers.
For Draft 2020-12 schema validation, use [Std.Text.Json.Schema](schema.md).

## Errors and object views

`CodecError` is a record with four fields:

| Field | Type | Description |
| --- | --- | --- |
| `Kind` | `ErrorKind` | Failure category |
| `Path` | `string` | Path identifying the failing JSON location, rooted at `$` |
| `Offset` | `int64` | Zero-based byte offset in the input, or `0` for writer errors |
| `Message` | `string` | Human-readable failure description |

`ErrorKind` defines these variants:

- `ParseFailure`: The input bytes are not valid UTF-8 JSON.
- `TypeMismatch`: A JSON value has the wrong kind or invalid numeric syntax.
- `MissingField`: A required object field is absent.
- `UnknownField`: An object contains a field outside the allowed list.
- `OutOfRange`: A number falls outside the target type's range.
- `InvalidVariant`: A JSON value does not match any valid enum variant.
- `DuplicateField`: An object repeats a field name.
- `TooDeep`: A constructed value exceeds the JSON nesting limit of 256 levels.
- `WriteFailure`: Generic failure while encoding a value.

`ObjectView` stores `Offset` (the byte offset of `{`), `Keys`, and parallel `Values` node indices.
`RequireObject` returns an `ObjectView` after confirming the node is an object without duplicate keys.

## Path grammar

Path helpers produce diagnostic paths rooted at `$`:

| Routine | Result |
| --- | --- |
| `RootPath()` | `$` |
| `FieldPath(Base, Name)` | `Base.Name` for simple keys, or `Base["..."]` otherwise |
| `IndexPath(Base, Index)` | `Base[Index]` with a zero-based index |

`FieldPath` uses dot notation when `Name` is non-empty and contains no byte with value `<= 32`
(control bytes and space) and none of `"`, `'`, `.`, `[`, `\`, or `]`.
All other names use bracket notation with `Json.Quote(Name)`.
Examples: `$.home.zip`, `$.tags[1]`, `$["a.b"]`, `$["a b"]`, and `$[""]`.

## Document and object helpers

| Routine | Behavior |
| --- | --- |
| `ParseDocument(Bytes)` | Parses UTF-8 JSON. Maps `Json.ParseError` to `ErrorKind.ParseFailure` at `$`. |
| `IsNull(Doc, Index)` | Returns `true` when the node at `Index` is JSON `null`. |
| `RequireObject(Doc, Index, Path)` | Requires an object with unique keys. Reports `DuplicateField` at the duplicate value offset. |
| `RejectUnknownFields(Doc, Obj, Known, Path)` | Reports `UnknownField` for the first key not in `Known`. |
| `RequireField(Doc, Obj, Name, Path)` | Returns the value node index, or `MissingField` at `Obj.Offset`. |
| `OptionalField(Doc, Obj, Name)` | Returns `None` for an absent field or JSON `null`; otherwise `Some(Index)`. |
| `RequireArray(Doc, Index, Path)` | Requires an array and returns its element node indices. |
| `InvalidVariantError(TypeName, Value, Path, Offset)` | Builds an `ErrorKind.InvalidVariant` diagnostic. |

Raw duplicate keys and nesting deeper than 256 in input bytes fail inside `ParseDocument` with
`ErrorKind.ParseFailure`.
`RequireObject` checks duplicate keys for documents constructed in memory or passed directly as a
`JsonDocument`.
Because `JsonNode` stores value offsets rather than key offsets, `DuplicateField` and `UnknownField`
report the byte offset of the field's value node.
`MissingField` reports `Obj.Offset`, the byte offset of the enclosing `{`.

### Optional fields

`OptionalField` maps both an absent field and a JSON `null` value to `None`.
Encoders represent `None` with `EncodeNull()`, which emits `null`.
This loses the distinction between an omitted field and an explicit `null` during round-trips.

## Scalar decoders

All scalar decoders accept `(Doc, Index, Path)` and return `result of [T, CodecError]`.

- `DecodeBool`, `DecodeString`
- `DecodeInt8`, `DecodeInt16`, `DecodeInt32`, `DecodeInt64`, `DecodeInt128`
- `DecodeUInt8`, `DecodeUInt16`, `DecodeUInt32`, `DecodeUInt64`, `DecodeUInt128`
- `DecodeFloat32`, `DecodeFloat64`, `DecodeFloat128`, `DecodeDecimal`

Integer decoders distinguish syntax errors from range errors:

- Non-numbers, strings, booleans, fractions (`1.5`, `1.0`), exponents (`1e2`), and malformed number
  spellings fail with `ErrorKind.TypeMismatch`.
- Pure JSON integers outside the target type bounds fail with `ErrorKind.OutOfRange`.
- Negative JSON integers (including `-0` and `-1`) decoded into unsigned integer types fail with
  `ErrorKind.OutOfRange`.

Real and decimal decoders require a complete JSON number token.
They return `ErrorKind.TypeMismatch` for wrong kinds or invalid spellings, and `ErrorKind.OutOfRange`
for overflow, underflow, or coefficient limit failures from [Std.Text.Parse](../parse.md).

## Encoder helpers

Encoder helpers wrap `Std.Text.Json.Writer`:

- `EncodeNull()`, `EncodeBool(Flag)`, `EncodeString(Text)`
- `EncodeInt64(Number)`, `EncodeUInt64(Number)`, `EncodeInt128(Number)`, `EncodeUInt128(Number)`
- `EncodeFloat32(Number)`, `EncodeFloat64(Number)`, `EncodeFloat128(Number)`, `EncodeDecimal(Number)`
- `EncodeArray(Items, Path)` and `EncodeObject(Fields, Path)`
- `Finish(Item)` returns a compact JSON `string`.
- `FinishBytes(Item)` returns compact UTF-8 JSON bytes.

`EncodeFloat32`, `EncodeFloat64`, and `EncodeFloat128` require finite numbers.
`EncodeArray` and `EncodeObject` map writer failures to `ErrorKind.TooDeep` and
`ErrorKind.DuplicateField` with `Offset := 0`.

## Generating record codecs

Use `fpas codec json` to generate an FPAS unit from checked record types:

```sh
fpas codec json app.fpasproj --type App.Model.Profile --unit App.JsonCodecs --output app/jsoncodecs.fpas
```

| Option | Purpose |
| --- | --- |
| `--type UNIT.RECORD` | Select one exported non-generic record type (repeatable, required). |
| `--unit NAME` | Set the generated FPAS unit name (required). |
| `--output FILE` | Set the destination `.fpas` file path (required). |
| `--allow-unknown` | Accept unknown JSON keys instead of returning `UnknownField`. |
| `--doc-link PATH` | Add a relative `Documentation` link comment to the generated unit. |

The generator checks `INPUT` with the compiler's parser and semantic driver.
It rejects private fields, generic records, recursive record cycles, owned resources,
enums with payload variants, `option of [option]`, and unsupported field types before emitting code.
The generator formats the complete unit with the compiler formatter before publishing it.
Run `fpas fmt --check` on the generated file to check the layout.
Each generated unit carries a `// fpas-json-codec-key: <hex>` stamp over the generator version,
options, and full transitive shapes of all reachable records and enums.
When the output is valid UTF-8 and contains the matching header stamp, the command reports `cached: true`
and leaves the file unchanged.

## Source and tests

- [Codec runtime helpers](../../../../../src/fpas/std/text/json/codec.fpas)
- [Handwritten reference codec and tests](../../../../../tests/fpas/std/text/json/codec.fpas)
- [Generator end-to-end tests](../../../../../tests/native/text/jsoncodec.fpas)
