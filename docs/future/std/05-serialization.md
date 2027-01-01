# Phase 5. Serialization and archives

Use [phase 2](02-functional.md) for fallible traversal, [phase 3](03-streams.md) for bytes and [phase 4](04-text.md) for text.
Keep the data model, wire representation and filesystem extraction policies separate.

## 5.1. Share a checked type description

The [JSON generator](../../pascal/std/text/json/codec.md) accepts selected exported records.
Compare its checked type information with [reflection](../../pascal/std/reflection.md) before adding runtime metadata.

1. Inventory field names, visibility, declaration order, defaults, type arguments, enum payloads and optional values.
   Record which properties the generator can obtain at compile time. Add runtime metadata only for an identified runtime caller.
2. Build one description per concrete type. Resolve substituted generic arguments before visiting fields.
   Detect recursive paths and report the full field path for unsupported types.
3. Generate codecs for closed generic records first. Then define one tagged representation for enums with payloads.
   Distinguish an absent field from an explicit null. Reject ambiguous nested options until a lossless representation exists.
4. Keep owned resources, callable values and private fields out of automatic construction.
   Test stable output order and diagnostics for conflicting names or tags.
5. Generate [JSON Schema](../../pascal/std/text/json/schema.md) from the same description.
   Map required fields, bounds, defaults and variant choices. Reuse shared definitions.
   Keep the validator independent so it can also check externally supplied schemas.

## 5.2. Add binary formats and extend YAML

| Format | First deliverable | Boundary tests |
| --- | --- | --- |
| `Std.Encoding.Cbor` | Bounded reader and writer for integers, bytes, text, finite numbers, booleans, null, arrays and maps | Duplicate keys, invalid text, unsupported tags, indefinite lengths and integer overflow |
| MessagePack | Reuse the visitor and limits. Preserve binary values separately from text. Document extension handling. | Unknown extensions, incompatible map keys, truncated lengths and excessive nesting |
| [YAML](../../pascal/std/encoding/yaml.md) | Add literal and folded block scalars, indentation and final newline rules. Follow with a document iterator. | Mixed indentation, document separators inside content, empty documents and budget exhaustion |

Specify map order and numeric conversions per format. Provide deterministic output where the profile defines it.
Do not force binary values through the JSON value model. Evaluate YAML aliases only with explicit expansion and cycle limits.

## 5.3. Extend archive profiles

- Add ZIP64 reading to [ZIP](../../pascal/std/archive/zip.md) before writing.
  Resolve size, offset and count sentinels. Check agreement between local headers, descriptors and the central directory.
  Test boundaries with small synthetic headers and a separate large sparse-file fixture where supported.
- Extend [TAR](../../pascal/std/archive/tar.md) with GNU long names and global PAX metadata.
  Specify precedence and reset rules for consecutive entries. Evaluate sparse files separately with a logical size budget.
- Apply [extraction checks](../../pascal/std/archive/extract.md) after resolving the final name.
  Preserve staged publication, total size limits and rejection of unsupported entry types.
  Test duplicate paths, conflicting metadata, cancellation and rollback after the last entry fails.

## 5.4. Support HTML text and templates

Introduce entity decoding and context-specific escaping before template substitution.
Define a bounded template parser with named fields, missing-field errors and source spans.
Start with plain text and HTML text nodes. Require a distinct policy for quoted attributes.
Reject unsupported output contexts. Keep script evaluation, arbitrary function calls and browser layout outside this API.

## Acceptance

- Generate code twice from identical inputs and compare bytes. Build the result in a separate consumer.
  Validate encoded values against the generated schema. Compare invalid cases for the constraints shared by both layers.
- Round-trip supported binary values with an independent reader. Test each decoder with fragmented input and every configured limit.
- Exchange ZIP64 and TAR fixtures with independent tools. Verify no published output after a failed extraction.
- Check empty, missing and repeated template fields, entity boundaries and the maximum rendered size.

[Roadmap](README.md) · [Verification](verification.md)
