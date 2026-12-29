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

## Delivered status

Implemented and verified natively on `windows-x86_64` and `linux-x86_64` (WSL2 Ubuntu):

- **3.1 [Std.Encoding.Csv](../../pascal/std/encoding/csv.md)**:
  Streaming UTF-8 CSV/TSV reader and deterministic writer (`Csv.Lexer`, `Csv.Writer`).
  Preserves offset, line, column, pending quotes, pending CR, and split UTF-8 across chunk boundaries.
  Hot-path optimization removed per-byte `result` boxes and added tight ASCII/UTF-8 run scanning
  (quick median `46.786 ms` -> `4.058 ms`, full `1,262,732` -> `231,781` allocs).
- **3.2 [Std.Encoding.Xml](../../pascal/std/encoding/xml.md)**:
  Streaming XML 1.0 (5e) + Namespaces 1.0 UTF-8 event reader and writer (`Xml.Names`, `Xml.Reader`, `Xml.Writer`).
  Normalizes character references, predefined entities, and CDATA into text.
  Rejects DTDs, external entities, undeclared prefixes, and duplicate expanded attributes before expansion.
- **3.3 [Std.Encoding.Yaml](../../pascal/std/encoding/yaml.md)**:
  Strict single-document YAML 1.2 configuration subset with string keys (`Yaml.Scanner`, `Yaml.Parser`, `Yaml.Writer`).
  Treats dates and YAML 1.1 `yes`/`no`/`on`/`off` tokens as strings.
  Rejects duplicate keys, cycles on write, anchors, aliases, explicit tags, directives, extra documents, and block scalars.
- **3.4 [Std.Encoding.Toml](../../pascal/std/encoding/toml.md)**:
  TOML 1.0 typed arena tree and deterministic writer (`Toml.DateTime`, `Toml.Lexer`, `Toml.Parser`, `Toml.Writer`).
  Uses `TomlFloat` for `inf`/`-inf`/`nan` because FPAS `float64` is finite-only.
  Keeps local dates, local times, local date-times, and offset date-times distinct and preserves `-00:00`, `Z`, and numeric offsets.
  Fixed O(n²) COW copy in `Toml.Writer` (`2,232.41 MiB` -> `89.34 MiB` managed, `2,127.98 MiB` -> `0.86 MiB` native, `53,828` -> `31` native allocs).
- **3.5 [Std.Text.Json.Codec](../../pascal/std/text/json/codec.md) and `fpas codec json`**:
  Shared typed runtime helpers, handwritten reference codec tests, and build-time code generator (`Compiler.Cli.Commands.Codec.*`).
  Validates transitive record and enum shapes through the existing parser and semantic driver with no new language syntax.
  Rejects private fields, generic records, recursive cycles, owned resources, payload enums, and unsupported field types.
  Embeds a `// fpas-json-codec-key: <hex>` cache stamp and verified byte-identical cross-project regeneration after nested type changes.

### Test verification

| Target | Command / suite | Result |
| --- | --- | --- |
| Windows x86-64 | `bin\fpas.exe check fpas.workspace` | `108/108` passed |
| Windows x86-64 | `tests/fpas/std/encoding-tests.fpasproj` | `54 passed, 0 failed` |
| Windows x86-64 | `tests/fpas/std/text-tests.fpasproj` | `66 passed, 0 failed` |
| Windows x86-64 | `tests/native/native-tests.fpasproj --filter JsonCodec` | `7 passed, 0 failed` |
| Windows x86-64 | `.\build.ps1 test --all` | CTest `8/8`, workspace `4066 passed, 2 failed` (timeout `EmitterChecksBufferLimitsAndSsaModule` passed solo in `24828 ms`; expected dev-vs-release `PublishedCompilerReproducesItself`) |
| Linux x86-64 (WSL2) | `tests/fpas/std/encoding-tests.fpasproj` | `54 passed, 0 failed` |
| Linux x86-64 (WSL2) | `tests/fpas/std/text-tests.fpasproj` | `66 passed, 0 failed` |
| Linux x86-64 (WSL2) | `tests/native/native-tests.fpasproj --filter JsonCodec` | `7 passed, 0 failed` |
| Linux x86-64 (WSL2) | `./build.sh test --all` | CTest `8/8`, workspace `4066 passed, 2 failed` (timeout `ParsesAllRepositorySources` passed solo in `14061 ms`; pre-existing `FP3095` in `DiagnosticCodes.EveryCodeHasANegativeTest`) |

### Benchmarks (`benchmarks/runner/benchmarks.fpasproj -- --only formats --iterations 3 --warmup 1`)

| Case | Win Median | Win RSS | Win Alloc | Win Native | Linux Median | Linux RSS |
| --- | --- | --- | --- | --- | --- | --- |
| `formats-csv-parse` | `181.1 ms` | `15.7 MiB` | `22.8 MiB` | `2.4 MiB` | `156.8 ms` | `14.0 MiB` |
| `formats-csv-write` | `107.5 ms` | `14.8 MiB` | `13.6 MiB` | `2.3 MiB` | `81.4 ms` | `13.1 MiB` |
| `formats-xml-parse` | `235.2 ms` | `12.9 MiB` | `31.2 MiB` | `292.1 KiB` | `223.7 ms` | `11.0 MiB` |
| `formats-xml-write` | `299.0 ms` | `13.8 MiB` | `44.5 MiB` | `856.9 KiB` | `266.8 ms` | `11.6 MiB` |
| `formats-yaml-parse` | `152.3 ms` | `13.6 MiB` | `48.9 MiB` | `304.7 KiB` | `112.9 ms` | `11.6 MiB` |
| `formats-yaml-write` | `264.4 ms` | `15.2 MiB` | `83.3 MiB` | `588.2 KiB` | `223.3 ms` | `13.9 MiB` |
| `formats-toml-parse` | `233.0 ms` | `14.7 MiB` | `61.3 MiB` | `300.0 KiB` | `317.2 ms` | `12.7 MiB` |
| `formats-toml-write` | `374.3 ms` | `16.1 MiB` | `89.3 MiB` | `884.3 KiB` | `537.6 ms` | `14.7 MiB` |
| `formats-json-codec-decode` | `454.8 ms` | `18.5 MiB` | `99.4 MiB` | `1.3 MiB` | `639.8 ms` | `17.2 MiB` |
| `formats-json-codec-encode` | `240.4 ms` | `14.0 MiB` | `54.3 MiB` | `1.1 MiB` | `294.2 ms` | `12.2 MiB` |

### Remaining limits

- `Std.Encoding.Xml` excludes DTDs, external entities, and external resource loading by design.
- `Std.Encoding.Yaml` covers one UTF-8 configuration document with string keys and excludes anchors, aliases, explicit tags, directives, block scalars, and non-finite reals.
- `Std.Encoding.Toml` limits dates to years `0001..9999` (`Std.Time.Calendar`), accepts 1..9 fractional second digits, normalizes multiline CRLF to LF, and does not preserve comments or original whitespace across value round-trips.
- `Std.Text.Json.Codec` maps both absent and `null` optional fields to `None` and emits `None` as `null`.
- See [language-gaps.md](../language-gaps.md) for uniqueness loss on nested `var` fields, finite-only floats, and `fpas codec json` formatting and manifest integration notes.
