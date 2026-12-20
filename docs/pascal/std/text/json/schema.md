# Std.Text.Json.Schema

Parse, build, compile, and validate JSON Schema Draft 2020-12 documents over
[Std.Text.Json](../json.md). Import the validator with
`uses Std.Text.Json.Schema as Schema;` and the immutable builder with
`uses Std.Text.Json.Schema.Builder as SB;`.

## Documents and dialect

`ParseDocument(Bytes)` and `FromJson(Doc)` accept boolean schemas (`true` and
`false`) and object schemas. `Serialize(Doc)` writes compact JSON and preserves
key order, original number spellings, and unknown annotations.

When `$schema` is omitted, the document uses Draft 2020-12
(`https://json-schema.org/draft/2020-12/schema`). Any other `$schema` URI fails
with `SchemaError.UnsupportedFeature`. When `$vocabulary` is present, unknown
required vocabularies (`true`) fail with `SchemaError.UnsupportedFeature`, while
unknown optional vocabularies (`false`) are ignored.

## Compiling and validating

Call `Compile(Doc, Options)` or `CompileBytes(Bytes, Options)` once to build a
reusable `CompiledSchema`, then call `Validate(Compiled, Instance)` or
`ValidateBytes(Compiled, Bytes)` on each instance.

- References resolve JSON Pointers (RFC 6901 with percent-decoding), `$id` base
  URI changes, `$anchor`, `$dynamicAnchor`, `$dynamicRef`, local `$defs`, and
  caller-supplied `CompileOptions.ExternalDocuments`.
- Implicit network access is disabled. Unregistered external URIs fail with
  `SchemaError.UnresolvedRef`.
- Numbers use exact base-10 arithmetic for `integer`, `multipleOf`, `minimum`,
  `maximum`, `exclusiveMinimum`, `exclusiveMaximum`, `const`, `enum`, and
  `uniqueItems`.
  The validator preserves all exponent digits and compares normalized values without expanding powers of ten.
- `minLength` and `maxLength` count Unicode scalar values.
- `pattern` and `patternProperties` use [Std.Text.Regex](../regex.md).
  Unsupported ECMA-262 constructs (lookaround, backreferences, inline flags,
  and long Unicode property names such as `\p{Letter}`) fail compilation with
  `SchemaError.UnsupportedFeature`.
- By default, `format` is annotation-only per Draft 2020-12. Set
  `CompileOptions.FormatAssertion := true` to assert known formats (`date`,
  `time`, `date-time`, `uri`, `uri-reference`, `uuid`, `ipv4`, `ipv6`,
  `hostname`, `email`, `json-pointer`, `regex`).

### Limits and diagnostics

`Limits` bounds `MaxRefHops` (64), `MaxDepth` (128), `MaxDiagnostics` (64), and
`MaxExponentSpan` (1024 for `multipleOf`). Recursive schemas that advance
through the instance are permitted. Direct cycles without instance progress
abort with `ValidationReport.LimitReached`.

Each `ValidationIssue` reports `InstanceLocation` (RFC 6901 JSON Pointer),
`SchemaLocation`, `Keyword`, and `Message`. When `MaxDiagnostics` is reached,
`ValidationReport.Truncated` is set to `true`.

## Building schemas

`Std.Text.Json.Schema.Builder` constructs immutable `Node` values on top of
`Std.Text.Json.Writer`:

- Constructors: `Bool`, `Any`, `Object`, `Array`, `String`, `Integer`, `Number`,
  `Boolean`, `Null`, `OfType`, `Types`, `Nullable`, `Enum`, `Const`, `Ref`,
  `AllOf`, `AnyOf`, `OneOf`, `Not`, `IfThenElse`.
- Modifiers: `WithDraft2020_12`, `WithId`, `WithAnchor`, `WithDynamicAnchor`,
  `WithRef`, `WithDynamicRef`, `WithDef`, `WithTitle`, `WithDescription`,
  `WithDefault`, `WithAnnotation`, `WithProperty`, `WithProperties`,
  `WithRequired`, `WithAdditionalProperties`, `WithUnevaluatedProperties`,
  `WithPatternProperty`, `WithPropertyNames`, `WithMinProperties`,
  `WithMaxProperties`, `WithItems`, `WithPrefixItems`, `WithUnevaluatedItems`,
  `WithContains`, `WithMinItems`, `WithMaxItems`, `WithUniqueItems`,
  `WithMinLength`, `WithMaxLength`, `WithPattern`, `WithFormat`, `WithMinimum`,
  `WithMaximum`, `WithExclusiveMinimum`, `WithExclusiveMaximum`,
  `WithMultipleOf`.
- Output: `ToValue`, `Serialize`, and `Build`.

Absent properties are omitted from the generated schema; explicit JSON `null`
values use `Writer.Null()` or `Nullable(Inner)`.

## Source

| File | Responsibility |
| --- | --- |
| [schema.fpas](../../../../../src/fpas/std/text/json/schema.fpas) | Public parse, serialize, compile, and validate API |
| [builder.fpas](../../../../../src/fpas/std/text/json/schema/builder.fpas) | Public immutable JSON Schema builder |
| [builder/encode.fpas](../../../../../src/fpas/std/text/json/schema/builder/encode.fpas) | Builder encoding helpers over `Std.Text.Json.Writer` |
| [model.fpas](../../../../../src/fpas/std/text/json/schema/model.fpas) | Public and compiled schema types |
| [decimal.fpas](../../../../../src/fpas/std/text/json/schema/decimal.fpas) | Exact base-10 number parsing, comparison, and `multipleOf` |
| [equal.fpas](../../../../../src/fpas/std/text/json/schema/equal.fpas) | JSON Schema mathematical and structural equality |
| [pointer.fpas](../../../../../src/fpas/std/text/json/schema/pointer.fpas) | RFC 6901 JSON Pointer, URI splitting and resolution |
| [format.fpas](../../../../../src/fpas/std/text/json/schema/format.fpas) | Optional Draft 2020-12 format assertions |
| [resolve.fpas](../../../../../src/fpas/std/text/json/schema/resolve.fpas) | Static `$ref` and dynamic `$dynamicRef` resolution |
| [compiler.fpas](../../../../../src/fpas/std/text/json/schema/compiler.fpas) | Schema graph compilation and reference verification |
| [compiler/core.fpas](../../../../../src/fpas/std/text/json/schema/compiler/core.fpas) | Dialect, `$vocabulary`, anchor, and reference keywords |
| [compiler/keywords.fpas](../../../../../src/fpas/std/text/json/schema/compiler/keywords.fpas) | Vocabulary, type mask, numeric, string-array, and regex helpers |
| [compiler/scalars.fpas](../../../../../src/fpas/std/text/json/schema/compiler/scalars.fpas) | Validation and format keyword compilation |
| [compiler/state.fpas](../../../../../src/fpas/std/text/json/schema/compiler/state.fpas) | Compilation state and `$id` resource registration |
| [validate.fpas](../../../../../src/fpas/std/text/json/schema/validate.fpas) | Core validation engine, composition, conditionals, and references |
| [validate/containers.fpas](../../../../../src/fpas/std/text/json/schema/validate/containers.fpas) | Array, object, and unevaluated keyword evaluation |
| [validate/scalars.fpas](../../../../../src/fpas/std/text/json/schema/validate/scalars.fpas) | Generic, numeric, string, array, and object validation keywords |
| [validate/state.fpas](../../../../../src/fpas/std/text/json/schema/validate/state.fpas) | Validation context, cycle tracking, and annotation merging |

## Tests

- [Schema validation tests](../../../../../tests/fpas/std/text/schema.fpas)
- [Schema builder and stream assembly tests](../../../../../tests/fpas/std/text/schemabuilder.fpas)
