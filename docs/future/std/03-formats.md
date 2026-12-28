# Phase 3. Data formats

Support tabular data, structured documents, configuration files and typed JSON.
Use the [phase 2](02-diagnostics.md) benchmark API to measure parsing and writing separately.

## Shared rules

- Consume UTF-8 bytes. Preserve the absolute byte offset across chunk boundaries.
  Add line and column for text errors and a field path for conversion errors.
- Bound total input, nesting, individual values, container entries and generated output.
  Check the budget before expanding escapes or allocating a collection.
- Keep tokenization, document construction and conversion to application types separate.
  Reuse [UTF-8 validation](../../pascal/std/text/utf8.md) and [numeric parsing](../../pascal/std/text/parse.md).
- Record each supported profile and its excluded features. Return an explicit error for unsupported constructs.
  Never silently discard a document feature during conversion.

## 3.1. Std.Encoding.Csv

1. Read a row as an array of strings. Keep empty fields and trailing separators.
   Use comma by default and allow a tab delimiter through the same options.
2. Handle quoted delimiters, doubled quotes, embedded line breaks, CRLF and LF.
   Hold pending quotes and CR across chunks. A final unterminated quoted field fails at end of input.
3. Add optional header lookup with duplicate detection and an explicit row width policy.
   Keep the first row as data unless the caller requests a header.
4. Write rows with deterministic quoting, doubled internal quotes and CRLF by default.
   Test zero rows separately from a row with one empty field.

## 3.2. Std.Encoding.Xml

Begin with an XML 1.0 UTF-8 event reader. Emit start and end elements, attributes, text, comments and processing instructions.
Normalize character references and CDATA into text. Track namespace declarations per element.
Reject undeclared prefixes, duplicate expanded attribute names, mismatched closing names and extra roots.

Exclude DTDs, external entities and external resource loading. Reject those declarations before expanding content.
Add a writer that escapes text and attributes, validates names and checks nesting.
Compare expanded names and text after reading the output. Test split entities and namespace shadowing.

## 3.3. Std.Encoding.Yaml

Define a YAML 1.2 subset for one configuration document with string keys.
Support block and flow sequences and mappings, quoted text and plain scalar values.
Specify the scalar grammar for null, boolean, decimal integer and finite real values.
Treat dates as text. Quote ambiguous strings on output.

Track indentation and source positions. Reject duplicate keys, cyclic references, anchors, aliases, explicit tags and extra documents.
Report unsupported block scalars until their indentation and line ending rules have tests.
Write a deterministic block representation. Check nested lists, empty collections and strings that look like numbers.

## 3.4. Std.Encoding.Toml

Target TOML 1.0. Build a typed tree for strings, integers, floats, booleans, arrays, tables and date or time values.
Keep local dates, local times, local date-times and offset date-times distinct.
Define a representation for non-finite float tokens before claiming full support.

Resolve dotted keys, quoted keys, table headers, inline tables and arrays of tables through one definition table.
Reject duplicate definitions and scalar-to-table conflicts at the second declaration.
Test multiline strings, escapes, integer boundaries and offset preservation.
Write deterministic TOML. Document that a value round trip can change comments and whitespace.

## 3.5. Automatic record conversion for Std.Text.Json

[Std.Text.Json](../../pascal/std/text/json.md) reads documents and writes values.
[Std.Reflection](../../pascal/std/reflection.md) describes public fields and their type IDs.
Those descriptors alone cannot read arbitrary field values or construct a typed record.

1. Establish expected behavior with a handwritten reference codec for a nested record.
   Include a required integer, optional string, array, nested record and fieldless enum.
2. Prove a build-time path from checked field types to ordinary typed reads and record construction.
   Use an explicit selection of record types and the existing parser and semantic driver.
   Keep generated operations independent of memory offsets and linked type IDs.
3. Map public field names exactly. Reject missing required fields, unknown keys and out-of-range numbers.
   Map absent or null optional fields to `None`. Emit `None` as null. Document the loss of that distinction.
4. Reject unsupported fields during codec generation. Start with records whose fields are all public and constructible.
   Detect recursive types, owned resources and unsupported enum payloads before generating code.
5. Include transitive field shapes and conversion settings in the cache key.
   Change a nested type in a referenced project. Verify that cached and clean builds select the same codec.
6. Reuse the JSON reader and writer. Keep [schema validation](../../pascal/std/text/json/schema.md) a separate operation.
   Defer automatic schema generation. If a new language construct is necessary, describe the gap and seek syntax approval.

## Completion

Run positive and negative fixtures for each profile. Record unsupported cases separately.
Compare generated and handwritten JSON results, field paths and range errors.
Measure throughput and peak memory for large rows, deep trees and repeated record conversion.
Apply the [shared checklist](verification.md) before [phase 4](04-archives.md).
