# TrueType parser

This plan defines the pure FPAS parser for `Std.Graphics.TrueType`.
Return to the [TrueType overview](README.md) for the full phase list.

## Goal

Decode validated TrueType font bytes into an immutable `Font` record with metrics, code-point lookup, and outline commands.
Reuse the big-endian decoding style from [Std.Graphics.Png](../../../src/fpas/std/graphics/png.fpas) and [Std.Graphics.Jpeg](../../../src/fpas/std/graphics/jpeg.fpas).

## Module layout

Split the implementation by single concern under `src/fpas/std/graphics/truetype/`:

| Unit | Responsibility |
| --- | --- |
| `Std.Graphics.TrueType` | Public API, `Font` handle or record, `Glyph`, `Outline`, and `FontError`. |
| `Std.Graphics.TrueType.Reader` | Big-endian integer reads, fixed-point helpers (`F2Dot14`, `Fixed`), and slice bounds checks. |
| `Std.Graphics.TrueType.Tables` | SFNT offset table, table directory lookup, and parsing for `head`, `maxp`, `hhea`, `hmtx`, `OS/2`, and optional `kern`. |
| `Std.Graphics.TrueType.Cmap` | Encoding record selection and lookup for format 4 and optional format 12. |
| `Std.Graphics.TrueType.Glyphs` | `loca` offsets, simple glyph flags and delta coordinates, and recursive composite glyph decoding. |

## Required tables

| Table | Extracted data |
| --- | --- |
| `head` | `unitsPerEm`, global bounding box, `indexToLocFormat` (16-bit vs 32-bit `loca`). |
| `maxp` | `numGlyphs`, optional max contour and component limits. |
| `hhea` | `ascent`, `descent`, `lineGap`, and `numberOfHMetrics`. |
| `hmtx` | Per-glyph `advanceWidth` and `leftSideBearing`. Reuse the last advance width after `numberOfHMetrics`. |
| `cmap` | Prefer Windows Unicode full (platform 3, encoding 10), then Windows Unicode BMP (3, 1), then Unicode (0, 3/4). |
| `loca` | Byte offsets into `glyf` for each glyph index plus the sentinel end offset. |
| `glyf` | Contour point arrays with on-curve flags and composite component records. |
| `OS/2` (optional) | Typographic ascender, descender, and line gap when `useTypoMetrics` is set. |
| `kern` (optional) | Format 0 horizontal kerning pairs stored for fast lookup. |

Reject fonts that use CFF (`CFF ` or `CFF2`) without a `glyf` table, and return a clear `FontError` variant.

## Character mapping and outlines

### `cmap` lookup

- Format 4 covers the Basic Multilingual Plane (`U+0000` through `U+FFFF`), including ASCII and German umlauts (`äöüÄÖÜß`).
- Validate segment order, `searchRange`, `idDelta`, and `idRangeOffset` before reading `glyphIdArray`.
- Format 12 is optional for code points above `U+FFFF`. Map missing scalars to glyph index 0 (`.notdef`).

### Simple glyphs

1. Read `numberOfContours`, bounding box, and `endPtsOfContours`.
2. Skip bytecode instructions after checking their length against the glyph slice.
3. Expand repeat flags (`0x08`) until every contour point has one flag byte.
4. Decode signed X and Y deltas into absolute font-unit coordinates.
5. Insert implied on-curve midpoints between two consecutive off-curve points so every curve segment is an explicit quadratic Bézier curve `(P0, P1, P2)`.

### Composite glyphs

Composite glyphs (`numberOfContours < 0`) assemble multiple sub-glyphs.
Many Latin fonts build `ä`, `ö`, `ü`, and accented letters as composite glyphs.

- Support component flags for word vs byte arguments, X/Y offsets, uniform scale, separate X/Y scale, and 2×2 affine matrices (`F2Dot14`).
- Reject point-matching components only if unsupported, or implement index lookup against previously decoded contours.
- Enforce a strict recursion limit (for example, depth 8) and a maximum output point count per glyph to block cycles and bombs.

## Safety and validation

- Pass `Limits` with `MaxInputBytes`, `MaxGlyphs`, `MaxPoints`, `MaxContours`, and `MaxDepth`.
- Check every table offset and length with widening integer arithmetic before slicing.
- Validate `unitsPerEm` (16 through 16384), `endPtsOfContours` monotonicity, and `loca` monotonicity.
- Return `result of (T, FontError)` for every recoverable failure. Do not call `panic` on untrusted bytes.

## Tests

- Parse a small licensed `.ttf` fixture and check `unitsPerEm`, ascender, descender, and `advanceWidth` for ASCII and umlauts.
- Compare decoded points for one simple glyph and one composite glyph (`ä` or `ö`) against reference coordinates.
- Add negative tests for truncated headers, out-of-range table offsets, invalid `cmap` format 4 segments, decreasing `loca` offsets, and cyclic composite glyphs.
