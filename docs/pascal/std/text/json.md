# Std.Text.Json

Import with `uses Std.Text.Json as Json;`. `Json.Parse(Bytes)` reads
one UTF-8 document and returns `result of (JsonDocument, ParseError)`.
The parser accepts an initial UTF-8 BOM and up to 256 nested arrays or objects.
It rejects malformed UTF-8, unpaired surrogate escapes, duplicate object keys,
and trailing content.

Load a file with [`File.ReadBytes`](../io/fs/file.md).
Decode UTF-8 outside a JSON document with [`Std.Text.Utf8`](utf8.md).

## Reading

Use `Doc.GetNode(Doc.Root)` to read the root as a `JsonNode`.
Pass its `Value` field of type `JsonValue` to the numeric conversion routines.
`Position` is the zero-based byte offset in the input. A node index belongs to the
document that produced it. Use `Doc.NodeCount()` to get the node count.

| Routine | Result |
| --- | --- |
| `Field(Doc, Index, Name)` | An object property's value index |
| `Item(Doc, Index, Element)` | An array element's index, with a zero-based element number |
| `TryToInt64(Value)`, `TryToUInt64(Value)`, `TryToInt128(Value)`, `TryToUInt128(Value)` | A checked integer from an integer spelling |
| `TryToFloat16(Value)`, `TryToFloat32(Value)`, `TryToFloat64(Value)`, `TryToFloat128(Value)`, `TryToDecimal(Value)` | A checked real number in the selected precision |

Lookup routines return `None` for missing fields, invalid indices, or nodes
of the wrong kind. Numeric conversions return `None` for other JSON types
or values outside the target range. The integer routines require a spelling
without a fraction or exponent. The real routines use the rounding rules in
[Std.Text.Parse](parse.md). `NumberValue(Text)` retains the source spelling.

`JsonNode.Position` and `ParseError.Invalid(Position, Message)` use zero-based
byte offsets. An offset equal to the byte count denotes the end of the document.
The tokenizer decodes each unescaped string segment and each validated number
directly from its input byte range. If a segment contains invalid UTF-8, the
parser reports the start of the invalid sequence relative to the document.

## Writing

Use `Json.Serialize(Doc)` for the whole document and `Json.SerializeAt(Doc, Index)`
for one node. Both produce compact JSON and preserve object order and original
number spellings. Use `Json.Quote(Text)` for a JSON string literal.
`Quote` copies unchanged UTF-8 runs between escapes. It escapes control characters, double quotes and backslashes.

Import `Std.Text.Json.Writer` to construct a document. The scalar constructors
are `Null`, `Boolean`, `String`, `Integer`, `Unsigned`, `Real`, and `Decimal`.
`Document` converts an existing parsed document to a writer value.
`Integer` and `Unsigned` accept 128-bit operands. `Real` accepts a
`float128`. `Decimal` preserves decimal precision.

`Array(Items)` and `Object(Fields)` compose values. The object constructor
takes records written as `Writer.Field(Name := Text, Item := Value)`.
The constructors report errors for depth above 256 or duplicate object keys.
Call `Finish(Value)` to obtain a string.

## Example

```pascal run
program JsonExample;

uses Std.Console as Console;
uses Std.Text.Json as Json;
uses Std.Text.Json.Writer as Writer;

begin
  const Count: Writer.Field := Writer.Field(Name := 'count', Item := Writer.Integer(127));
  const Ready: Writer.Field := Writer.Field(Name := 'ready', Item := Writer.Boolean(true));
  const Value: Writer.Value := Writer.Object([Count, Ready]).Unwrap();
  const Doc: Json.JsonDocument := Json.Parse(Writer.Finish(Value).ToUtf8Bytes()).Unwrap();
  Console.WriteLn(Json.Serialize(Doc));
end;

end program;

```

```text stdout
{"count":127,"ready":true}
```

## Source

| File | Responsibility |
| --- | --- |
| [json.fpas](../../../../src/fpas/std/text/json.fpas) | Public parsing, lookup, conversions, and serialization |
| [model.fpas](../../../../src/fpas/std/text/json/model.fpas) | Document and node types |
| [reader.fpas](../../../../src/fpas/std/text/json/reader.fpas) | Parse arrays, objects, and complete documents |
| [tokens.fpas](../../../../src/fpas/std/text/json/tokens.fpas) | Validate JSON tokens |
| [writer.fpas](../../../../src/fpas/std/text/json/writer.fpas) | Compose typed JSON values |
| [jsontests.fpas](../../../../tests/fpas/std/text/jsontests.fpas) | SDK behavior tests |
| [json.fpas conformance program](../../../../tests/fpas/std/text/json.fpas) | Parse examples and failures |
