# TrueType parser

Phase 1 of the [TrueType plan](README.md) converts bytes into an immutable `Font`.
Keep the [loaders](loading.md) separate from table decoding.
Validate shared tables at load time and decode requested outlines on demand.
Return `FontError` for invalid input, unsupported features and exhausted limits, including failures during atlas generation.

## Table checks

Keep the public API in `Std.Graphics.TrueType`.
Split bounded reads, table validation, names, character mapping and glyph decoding into internal units.
Use big-endian reads and check every range against its immediate container before reading or allocating.

| Table | Required checks and results |
| --- | --- |
| SFNT directory | Check the signature, record count, table ranges and duplicate tags. Reject unsupported containers and outlines. |
| `head`, `maxp` | Check `unitsPerEm` in 16..16384, `indexToLocFormat` in 0..1 and a positive bounded `numGlyphs`. |
| `hhea`, `hmtx` | Require `1 <= numberOfHMetrics <= numGlyphs`. Read signed bearings and reuse the last advance for the remaining glyphs. |
| `OS/2` | Use typographic metrics when the version, size and `USE_TYPO_METRICS` flag permit. Otherwise use `hhea` ascent, descent and line gap. |
| `name` | Require supported names only for system discovery. Apply the [face selection rules](loading.md#face-selection). |
| `kern` | Support optional horizontal format 0 pairs by glyph ID. Ignore unsupported subtables after checking their lengths. |
| [`loca`](https://learn.microsoft.com/en-us/typography/opentype/spec/loca), `glyf` | Read `numGlyphs + 1` offsets. Double short offsets. Require nondecreasing offsets within `glyf`. |

Equal consecutive offsets describe an empty outline. Keep its advance and read no glyph header.
A glyph with a header and zero contours can also omit instructions.

## Character mapping

Choose one supported Unicode [`cmap`](https://learn.microsoft.com/en-us/typography/opentype/spec/cmap) subtable.
Prefer format 12 over format 4, then Windows Unicode over platform 0 within each format.
Use format 12 for the entire repertoire when selected.

- Check format 12 group order, disjoint ranges, scalar bounds and the last computed glyph ID.
- Check format 4 segment arrays, order and sentinel. Derive search bounds from the segment count.
- For a zero `idRangeOffset`, add `idDelta` to the character code modulo 65536.
- Otherwise resolve the offset from its own word. Preserve a zero entry and apply the delta only to nonzero entries.
- Reject out-of-range glyph IDs. Map missing scalars to glyph 0 (`.notdef`).

## Outlines

Follow the [OpenType glyph format](https://learn.microsoft.com/en-us/typography/opentype/spec/glyf).
Keep original point indices through composite assembly.

1. Check increasing contour endpoints. Bound and skip instruction bytes.
2. Expand repeat flags to exactly the required point count. Decode signed coordinate deltas with checked sums.
3. Decode composite arguments as signed offsets or unsigned point indices. Check each child ID before descent.
4. Apply at most one scale or matrix transform. Respect scaled and unscaled offset flags. Reject conflicting flags and default to unscaled offsets.
5. Align point references after transforming child points. Reject unsupported phantom point references explicitly.
6. Apply `USE_MY_METRICS` from the designated component. Check and skip trailing composite instructions.
7. Close each contour cyclically. Insert implied midpoints between adjacent off-curve points, including the last and first.
8. Preserve half units and transformed fractions. Emit lines and quadratic curves for the [rasterizer](rasterizer.md).

## Resource limits

Bound input bytes, tables, glyphs, contours, points, recursion depth and total component visits.
Track active glyph IDs to reject cycles while allowing reuse in separate branches.
Charge repeated and empty components against the work budget.
Cap total expanded geometry across each bake. Check arithmetic before narrowing, indexing or allocating.
Malformed data must never trigger `panic`.

## Verification

Build synthetic SFNT data from numeric fields in FPAS tests.
Check exact coordinates, advances, negative bearings, wrapped contours, transformed accents and inherited metrics.
Test both `loca` widths, empty glyphs, both mapping formats, supplementary scalars and missing characters.
Reject truncated slices, invalid repeats, bad offsets, cycles, excessive fan-out and invalid point references.
