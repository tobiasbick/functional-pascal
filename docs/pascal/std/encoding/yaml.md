# Std.Encoding.Yaml

Use `Std.Encoding.Yaml` to read and write a single UTF-8 YAML 1.2 configuration document with string mapping keys.
The unit uses an arena-indexed document tree (`YamlDocument`) with `YamlNode` records and `YamlValue` variants.

## Types

| Type | Purpose |
| --- | --- |
| `YamlValue` | Stores `NullValue`, `BoolValue(Flag)`, `IntValue(Number)`, `FloatValue(Number)`, `StringValue(Text)`, `SequenceValue(Items)`, or `MappingValue(Keys; Values)`. |
| `YamlNode` | Pairs a `YamlValue` with zero-based `Offset` and one-based `Line` and `Column`. |
| `YamlDocument` | Holds `Root` and `Nodes`, with `GetNode(Index)` and `NodeCount()`. |
| `Limits` | Configures positive budgets: `MaxInputBytes`, `MaxDepth`, `MaxNodes`, `MaxStringBytes`, `MaxEntries`, and `MaxOutputBytes`. |
| `ReadOptions` | Supplies `Budget: Limits` for `Read`. |
| `WriteOptions` | Supplies `Budget: Limits` for `Write`. |
| `YamlError` | Reports `Failure(Offset; Line; Column; Path; Message)` on read or write errors. |

Use `DefaultLimits()`, `DefaultReadOptions()`, and `DefaultWriteOptions()` to obtain positive default budgets.

## Read and look up values

1. Call `Parse(Bytes)` for default limits, or `Read(Bytes, Options)` for explicit budgets.
2. Inspect the root value through `Doc.GetNode(Doc.Root).Value`.
3. Call `Field(Doc, Index, Key)` to look up a string key in a mapping node.
4. Call `Item(Doc, Index, Element)` to look up a zero-based element in a sequence node.

`Read` skips an optional leading UTF-8 BOM and validates the full input as UTF-8.
It accepts one optional leading `---` marker and one optional trailing `...` marker.
An empty document or a document with only comments produces a single `NullValue` node.

### Supported subset

- Block sequences (`- item`), including compact nested mappings and sequences.
- Block mappings (`key: value`), including sequences aligned at the mapping key column.
- Flow sequences (`[a, b]`, `[]`) and flow mappings (`{a: 1, b: 2}`, `{}`) with optional trailing commas.
- Comments starting with `#` at line start or after whitespace outside quotes.
- Double-quoted strings with YAML 1.2 escapes (`\0`, `\a`, `\b`, `\t`, `\n`, `\v`, `\f`, `\r`, `\e`, `\"`, `\/`, `\\`, `\N`, `\_`, `\L`, `\P`, `\xXX`, `\uXXXX`, `\UXXXXXXXX`, and escaped line breaks).
- Single-quoted strings with `''` escaping.
- Strict YAML 1.2 plain scalars:
  - Null: `null`, `Null`, `NULL`, `~`, or empty value.
  - Boolean: `true`, `True`, `TRUE`, `false`, `False`, `FALSE`.
  - Decimal integer: optional `+`/`-` with ASCII digits, parsed with `Std.Text.Parse.Int64`.
  - Finite real: optional `+`/`-` with decimal fraction and/or exponent, parsed with `Std.Text.Parse.Float64`.
  - All other plain values, including YAML 1.1 words (`yes`, `no`, `on`, `off`) and dates, remain `StringValue`.

### Rejected input

`Read` rejects:

- Duplicate mapping keys (with source position and logical path).
- Non-string mapping keys (integers, booleans, null, or collections).
- Anchors (`&`), aliases (`*`), explicit tags (`!`), directives (`%`), and block scalars (`|`, `>`).
- Multiple documents, a second `---`, a stray `...`, or content after `...`.
- Tab characters in indentation.
- Invalid UTF-8 sequences, invalid escapes, surrogate code points, and unclosed quotes or flow collections.
- Out-of-range `int64` values, `.inf`, `+.inf`, `-.inf`, `.nan`, and floating-point overflow or underflow.
- Any input, depth, node count, string byte length, or entry count above `Options.Budget`.

The scanner checks `MaxStringBytes` before it expands escapes or appends decoded bytes.

## Write deterministic YAML

Call `Write(Doc, Options)` to serialize `Doc` as UTF-8 block YAML with two-space indentation and a trailing newline.

- Empty sequences serialize as `[]` and empty mappings serialize as `{}`.
- Mapping keys keep their stored order.
- Strings are double-quoted when empty, padded with whitespace, matching null/boolean/number/infinity/NaN spellings, starting with YAML indicators, or containing `: `, ` #`, quotes, backslashes, or control characters.
- Whole-number floats include `.0` when needed so they parse back as `FloatValue`.
- `Write` rejects out-of-range node indices, cyclic node graphs, duplicate mapping keys, non-finite floats, and budget overruns.

## Source and tests

- [Public facade](../../../../src/fpas/std/encoding/yaml.fpas)
- [Scanner and shared model](../../../../src/fpas/std/encoding/yaml/scanner.fpas)
- [Parser](../../../../src/fpas/std/encoding/yaml/parser.fpas)
- [Writer](../../../../src/fpas/std/encoding/yaml/writer.fpas)
- [Unit tests](../../../../tests/fpas/std/encoding/yaml.fpas)
