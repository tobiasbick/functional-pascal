# Phase 4. Text and localization

Use [phase 3](03-streams.md) for chunk boundaries. Keep [Unicode normalization](../../pascal/std/text/unicode.md),
[UTF-8](../../pascal/std/text/utf8.md) and invariant [formatting](../../pascal/std/text/format.md) available without locale data.

## 4.1. Consolidate text codecs

[Std.Text.Codecs](../../pascal/std/text/codecs.md) converts UTF-16 and UTF-32 in both byte orders, Latin-1 and Windows-1252.
The decoder retains partial code units and a pending high surrogate across calls. It reports absolute input byte offsets.
The encoder reports scalar offsets. Both check the cumulative output budget before appending a scalar.
Malformed Unicode always fails. Single-byte conversion uses strict errors unless the caller selects replacement.

The [environment reader](../../../src/fpas/std/process/environmentvariables.fpas) skips malformed Windows entries.
The [directory reader](../../../src/fpas/std/process/directories/host.fpas) rejects malformed paths.
Both stop at NUL. The [Windows input adapter](../../../src/fpas/std/ui/window/windows/text.fpas) skips unpaired surrogates.
It uses either NUL termination or a caller-supplied length.
All three share the [code unit routines](../../../src/fpas/std/text/codecs/units.fpas).
The codec itself preserves NUL.

### Step 4.1 verification

The [unit tests](../../../tests/fpas/std/text/codecs.fpas) check byte order marks, scalar boundaries, split pairs,
truncated input, single-byte tables, replacement and output limits.
The [Windows probe](../../../tests/native/window/queue.fpas) checks NUL handling, unpaired surrogates and exact UTF-8 budgets.

The [import tests](../../../tests/native/io/textstreams.fpas) pass the same gzip file through disk and loopback HTTP.
The HTTP client streams the response into an anonymous pipe.
Both paths decode UTF-16LE with a required mark and feed CSV incrementally.
Block sizes of 1, 3 and 4,096 bytes produce the same two rows.
An extra trailing byte produces the same incomplete-unit offset on both paths.

A separate Release check compared whole input with each two-block split for all six encodings.
Use [property generator](../../pascal/std/test/property.md) version 1 with live seeds 4,100 through 4,355.
Draw a length in `0..24`, output limit in `0..40` and bytes in `0..255`. Compare both text and error positions.
All 19,572 cases passed on each native host.

For interoperability, a Windows Release probe converted every Unicode scalar in ascending order in blocks of 1,024 code points.
It skipped the surrogate range and split each encoded block at the block index modulo the byte length.
The four Unicode encodings each round-tripped 1,112,064 scalars.
The probe also checked all 256 Latin-1 and 251 defined Windows-1252 byte values.
GNU libc 2.43 `iconv` on Linux confirmed the bytes in both directions.
The handbook example also ran on `wasi-wasm32` in Release mode.

On `b10cd6ace` with step 4.1 applied, both published SDKs passed `fpas sdk test --all`.
The runs included the workspace check, handbook examples and native tests.
On each host a consumer outside the checkout looked up the new export and ran the example.

| Target | Passed | Failed |
| --- | ---: | ---: |
| Windows x86-64 | 4,525 | 0 |
| Linux x86-64 on WSL2 | 4,542 | 0 |

After the full runs, a UTF-8 output limit test replaced a duplicate TCP test.
Two Windows-1252 euro signs require six UTF-8 bytes. A five-byte budget fails at input byte one.
All four cases in the updated import test unit passed on both hosts.

## 4.2. Introduce explicit locale data

[Std.Globalization](../../pascal/std/globalization.md) supplies explicit locale selection and formatting.
The invariant root and four language profiles cover German, US English, Turkish and Polish.
The [CLDR JSON 48.0.0 generator](../../../tools/globalization/generate.fpas) checks the selected patterns and integer cardinal rules.
See the [data sources and update procedure](../../pascal/std/globalization.md#rebuild-the-catalogue).

[Host discovery](../../pascal/std/globalization.md#host-discovery) is optional.
[Comparison and casing](../../pascal/std/globalization.md#comparison-and-casing) loads Unicode tables separately from number and date formatting.
The Latin ordering covers selected letter sequences. Persistent keys carry the selected tag, data releases and ordering revision.

### Step 4.2 verification

The eight [locale tests](../../../tests/fpas/std/globalization/locale.fpas) and the [Berlin clock test](../../../tests/fpas/std/time/zones.fpas)
passed on Windows x86-64 and Linux x86-64 under WSL2.
Two tasks displayed the same decimal and instant with German and US English settings.
The invariant decimal and RFC 3339 values stayed unchanged.
The TZif fixture covered both the spring gap and the autumn overlap.
Linux probes selected `de-DE`, `en-US` and `und` through `LC_ALL`, `LC_MESSAGES` and `LANG` respectively.
All three wrote `1234.56` for the invariant decimal.

Keep TZif delivery separate from locale selection on Windows.
Four files from tzdata 2026f for Berlin, New York, Istanbul and Warsaw totaled 10,437 bytes.
A four-zone package would omit other zones in the same countries and require independent updates.
Applications can pin a database release with [OpenFrom or FromTzif](../../pascal/std/time/zones.md).
The SDK adds no zone files.

### Locale data cost

The six Windows SDK source files occupy 22,816 bytes including the 1,924-byte generated catalogue.
The table shows Windows x86-64 Release programs built from `b10cd6ace` with steps 4.1 and 4.2.
Each program printed the selected tag and elapsed nanoseconds.
The baseline used the literal `de-DE`. The next program called `Resolve` with `Exact` and read `Tag`.
The last program also built a key for `Äpfel` and read its locale tag.

| First operation | Executable bytes | Median µs (range) | Allocations | Peak heap bytes | Peak resident bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Literal | 600,084 | 1.9 (1.6–2.7) | 304 | 27,665 | 7,811,072 |
| Resolve | 646,676 | 50.4 (46.5–60.6) | 414 | 38,048 | 7,897,088 |
| Resolve and build key | 1,084,436 | 87.7 (84.6–113.6) | 608 | 1,033,001 | 9,424,896 |

Alternate the three executables for nine runs each. Use `Time.MonotonicNanoseconds` around the first operation.
These times exclude process startup and static initialization.
Use five separate [profile runs](../../pascal/program-structure/cli/profiling.md) for median process allocations and memory peaks.
The comparison program also includes Unicode normalization and case data.

## 4.3. Translate messages and extend text search

[Std.Globalization.Messages](../../pascal/std/globalization/messages.md) checks an entire UTF-8 catalogue before use.
One argument schema applies to every translation of a stable key.
The renderer selects an exact, parent or root translation before it chooses the integer plural form.
It returns the actual tag and form with the expanded message. The caller controls display.

[Unicode text mode](../../pascal/std/text/regex.md#unicode-text-mode) adds Script values to the existing property tests.
It uses Unicode 17 default word boundaries for `\b` and `\B`.
ASCII shorthands and general categories keep their existing behavior.
A script test uses one consuming instruction. A boundary assertion reads a flag prepared once per input position.
The limit remains 16,384 instructions.

### Step 4.3 verification

Windows x86-64 and Linux x86-64 under WSL2 passed five [message tests](../../../tests/fpas/std/globalization/messages.fpas)
and nine tests selected by the `Regex` filter in the [text project](../../../tests/fpas/std/text-tests.fpasproj).
The latter include eight [regex tests](../../../tests/fpas/std/text/regex.fpas) and a schema integration test.
A Windows Release probe also checked the exact 1 MiB input limit, 1,024 and 1,025 keys, and 32 and 33 arguments.

The [Unicode verifier](../../../tools/unicode/verify.fpas) checked 1,944 word boundary rows
and all 2,287 script rows from Unicode 17.0.0 on both hosts.
The generated [search tables](../../../src/fpas/std/text/unicode/data/search.fpas) occupy 29,486 source bytes in the Windows SDK.
They contain 175 script names including `Unknown`, 984 script ranges and 1,100 word break ranges.
The decoded range arrays hold 25,008 bytes before array headers.
Only searches with Unicode boundary assertions allocate the additional flag array.

A Windows Release probe compiled `\b\p{L}+\b` in default mode and called `FindAll` on `one two` with limit 2.
The executable grew from 818,708 to 901,140 bytes between steps 4.2 and 4.3.
Across five alternating profile runs the median peak heap grew from 579,589 to 746,002 bytes.
Median peak resident memory grew from 8,749,056 to 9,052,160 bytes.
The default matcher also links the search and emoji property tables. The Unicode option controls how the matcher uses them.

## Acceptance

- Round-trip all representable single-byte values. Check surrogate boundaries, invalid scalars and both byte orders.
- Process the same compressed CSV from disk and HTTP. Compare rows and error offsets across block sizes.
- Format the same instant and decimal in two locales concurrently. Verify stable protocol output under both process settings.
- Check message fallback, plural selection, combining characters, sort order and daylight saving transitions.
  Report data coverage and the cost of the optional tables.

[Roadmap](README.md) · [Verification](verification.md)
