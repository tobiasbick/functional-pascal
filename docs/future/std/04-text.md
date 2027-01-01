# Phase 4. Text and localization

Use [phase 3](03-streams.md) for chunk boundaries. Keep [Unicode normalization](../../pascal/std/text/unicode.md),
[UTF-8](../../pascal/std/text/utf8.md) and invariant [formatting](../../pascal/std/text/format.md) available without locale data.

## 4.1. Consolidate text codecs

The [environment reader](../../../src/fpas/std/process/environmentvariables.fpas) and
[host directory reader](../../../src/fpas/std/process/directories/host.fpas) each decode UTF-16.
The [Windows input adapter](../../../src/fpas/std/ui/window/windows/text.fpas) also processes UTF-16.

1. Compare their handling of embedded zeroes, invalid pairs and incomplete input.
   Separate operating system string termination from the codec.
2. Add public UTF-16 and UTF-32 encoders and decoders with explicit byte order and byte order mark policies.
   Retain partial units and a pending high surrogate across calls. Reject an incomplete final unit.
3. Add Latin-1 and Windows-1252 tables. Define the behavior of undefined bytes and characters with no target representation.
   Default to a conversion error. Require an explicit replacement policy for lossy output.
4. Return the absolute byte offset on decode failure and the scalar offset on encode failure.
   Check result size before expansion. Test each possible split of short sequences.
5. Migrate each duplicate decoder after its host-specific tests pass. Keep the low-level codec independent of process and UI units.

## 4.2. Introduce explicit locale data

Use the reserved `Std.Globalization` home. Represent a locale with a validated language tag and immutable data.
Make operating system locale discovery a separate operation. Keep protocol and configuration formats independent of the process locale.

- Define fallback from an exact tag through parent locales to a documented root.
  Expose the selected locale and missing-data errors. Prevent fallback cycles.
- Choose a versioned data source. Record its license, generator, supported locales and update procedure.
  Measure SDK size, load time and resident memory before expanding coverage.
- Start with German and US English for formatting. Add Turkish casing and Polish plural fixtures to exercise different rules.
  Keep engine behavior separate from the installed set of locales.
- Define number grouping, decimal separators, rounding, currency codes and negative values.
  Test decimal input independently from floating-point display.
- Format dates and times with [Calendar](../../pascal/std/time/calendar.md) and [Zones](../../pascal/std/time/zones.md).
  Evaluate an optional versioned TZif data package for Windows. Preserve explicit directory and byte sources.
- Add locale-aware comparison, sort keys and casing. Include the data version in persistent sort key metadata.
  Keep identifier comparison and dictionary key equality stable.

## 4.3. Translate messages and extend text search

1. Load a bounded message catalogue with stable keys, named arguments and plural forms.
   Check missing keys, unknown placeholders, conflicting argument types and fallback order.
2. Select plural forms from the count and locale. Keep message selection independent of the GUI or terminal host.
3. Reuse the [regex engine](../../pascal/std/text/regex.md) support for Unicode general categories.
   Evaluate script properties and Unicode word boundaries with an explicit mode.
   Preserve ASCII shorthand semantics and the matcher state budget.

## Acceptance

- Round-trip all representable single-byte values. Check surrogate boundaries, invalid scalars and both byte orders.
- Process the same compressed CSV from disk and HTTP. Compare rows and error offsets across block sizes.
- Format the same instant and decimal in two locales concurrently. Verify stable protocol output under both process settings.
- Check message fallback, plural selection, combining characters, sort order and daylight saving transitions.
  Report data coverage and the cost of the optional tables.

[Roadmap](README.md) · [Verification](verification.md)
