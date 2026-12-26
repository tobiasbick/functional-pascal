# Glyph coverage and atlas packing

Phase 2 of the [TrueType plan](README.md) produces a device-independent atlas.
`Bake(Font, Scalars, PixelsPerEm, Limits)` returns an atlas or a `FontError`.
The atlas contains a `Std.Graphics` RGBA image, scalar mappings, glyph metrics, pair adjustments and line metrics.
Keep the [game adapter](game-ui.md) outside the graphics unit.

## Geometry

1. Deduplicate requested scalars and include glyph 0. Share one rectangle for scalars that map to the same glyph.
2. Scale by `PixelsPerEm / unitsPerEm` in floating point. Flip the Y axis once.
3. Derive line height from ascent minus signed descent plus line gap. Round up to a positive logical height.
4. Use the scaled ascent for the first baseline. Keep advances, bearings and kerning fractional until placement.
5. Subdivide quadratic curves with De Casteljau's algorithm. Bound control-point distance to the finite chord, including zero-length chords.
6. Start with a 0.25 pixel tolerance. Fail if depth or segment limits prevent the requested accuracy.
7. Round ink bounds outward. Record signed offsets from the pen and baseline. Keep atlas padding separate from ink bounds.

An empty outline advances the pen without allocating a rectangle or emitting a sprite.
Check transformed bounds, total segments, raster work, pixels and byte counts before allocation or iteration.

## Coverage

Build an independent supersampling reference in tests first.
Classify each subpixel sample by non-zero winding and average the binary results.

For production, integrate filled spans in each pixel row.
Split at edge endpoints and crossings so the active edge order stays stable.
Skip horizontal edges and use half-open Y intervals to count shared vertices once.
Sort crossings and accumulate signed winding from left to right.
Integrate each span with non-zero winding once, clipped to each pixel.
Taking the absolute value of summed signed areas can count the same covered region twice.

Write white RGB and straight alpha rounded to 0..255.
Keep white RGB in zero-alpha gutters for [linear filtering](rendering.md#phase-4-linear-sampling).

## Packing

- Sort by descending padded height, descending width, then glyph ID.
- Use the first shelf with enough space. Start a new shelf when necessary.
- Start at 256×256 and double the side within the configured image and memory limits. Return an error if packing fails.
- Keep at least two gutter texels around each coverage rectangle. Exclude gutters from sprite sources.
- Keep solid fills on the existing bitmap texture. Reserve no solid texel in the font atlas.
- Bake once per face, size and requested set. Upload once per renderer. Keep the results in memory.

## Verification

- Check exact areas for rectangles, holes, touching edges and coincident contours. Two identical 40% fills must produce 40% coverage.
- Compare curves, thin strokes and overlapping accents with a 64×64 reference sample grid per pixel.
- Use the same flattened segments for the coverage comparison. Test curve approximation separately against the original curve.
- Require at most eight alpha levels of error on the reference cases. Check analytically known areas within one level.
- Check empty glyphs, deterministic packing, bounds, non-overlap, transparent gutters and failure at each resource limit.
- Measure release bake time, peak temporary bytes and final atlas size for the [pilot repertoire](game-ui.md#pilot-application).
