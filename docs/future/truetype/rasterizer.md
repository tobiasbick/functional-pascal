# Rasterizer and atlas packing

This plan covers turning decoded glyph outlines into a packed RGBA texture atlas.
Return to the [TrueType overview](README.md) or read [TrueType parser](parser.md) first.

## Shared geometry step

1. Scale outline coordinates from font units to target pixel size using `PixelHeight / unitsPerEm`.
2. Flip the Y axis from font space (Y up) to image space (Y down).
3. Flatten each quadratic Bézier curve `(P0, P1, P2)` into line segments with a configurable tolerance (for example, `0.25` px in AA mode).
4. Record the tight integer bounding box of each glyph plus padding.

Subdivide recursively with De Casteljau's algorithm until the midpoint distance from the chord `(P0, P2)` is below tolerance.
Enforce a subdivision depth limit so degenerate curves terminate.

## Phase 2: Anti-aliased coverage atlas

Use analytical scanline area accumulation to produce grayscale coverage in `[0, 255]`.
This matches the straight-alpha blending already active in [pipeline.fpas](../../../src/fpas/std/graphics/vulkan/pipeline.fpas).

1. Allocate a float buffer for `width × height` coverage values initialized to zero.
2. Walk each flattened edge `(x0, y0) -> (x1, y1)` and skip horizontal edges.
3. For each crossed scanline row, accumulate signed edge coverage (exact trapezoid area) and running winding across the row.
4. Resolve final pixel alpha with the non-zero winding rule (`clamp(|sum|, 0, 1)`).
5. Write white RGB (`255, 255, 255`) and the quantized alpha byte into the RGBA atlas.

Why non-zero winding: overlapping contours in variable or free TrueType fonts render cleanly without hollow intersections when contour orientation is consistent.

## Phase 4: Distance-field generation

A distance field stores signed distance to the nearest glyph edge instead of final alpha coverage.
A single atlas baked at 32 to 48 px per glyph supports smooth scaling, crisp outlines, and drop shadows.

### Distance-field trade-offs

| Format | Channels | Strengths | Trade-offs |
| --- | --- | --- | --- |
| Single-channel SDF | 1 (alpha or R) | Simple, fast, robust on complex contours, small implementation. | Slightly rounds sharp corners at large zoom factors. |
| Three-channel MSDF | 3 (R, G, B) | Preserves sharp corners at high magnification with `median(R, G, B)`. | Needs corner detection, edge coloring, and careful handling of tiny loops. |

Start with single-channel SDF if predictable corner rounding is acceptable.
Choose MSDF when large display titles or heavily zoomed labels need crisp corners.

### Generation steps

1. Compute the glyph bounding box at the chosen field resolution (for example, `40` px) and add a fixed distance spread margin (`Padding := Spread`, for example, 4 to 8 texels).
2. For each output texel center `(x, y)`, find the minimum unsigned distance to all line segments and quadratic Bézier curves.
3. Determine the sign (inside vs outside) using the winding number of the contours at `(x, y)`.
4. Map signed distance from `[-Spread, +Spread]` into `[0, 1]` and encode as 8-bit unsigned values (`127` or `128` sits on the edge).
5. For MSDF only, assign edge colors (cyan, magenta, yellow) so adjacent edges at sharp corners never share the same missing channel.

Keep a tight spatial check (for example, segment bounding-box rejection) so texels far from a curve skip exact curve distance math.

## Shelf atlas packer

A deterministic shelf packer keeps implementation small and predictable.

1. Reserve a 1×1 solid white texel at a known corner coordinate (for example, `(0, 0)` or bottom-right) for solid UI borders and panels.
2. Sort requested glyphs by descending height so shelves stay tightly packed.
3. Place each glyph into the first shelf where it fits with `Padding` texels on all sides.
4. Start a new shelf below the tallest glyph in the previous shelf when no shelf fits.
5. Grow the atlas power-of-two size (for example, `256×256` -> `512×512` -> `1024×1024`) up to a configured limit, or return an error if the glyph set exceeds the limit.

Always keep at least 1 px transparent padding between glyphs (2 px or more for linear filtering and distance fields) to prevent texture bleeding.

## Caching and startup budget

- Default baked character sets for Latin games: ASCII `32..126` plus Latin-1 Supplement `160..255` (191 glyphs total, covering English and German).
- Measure bake time in debug and release builds on target hardware.
- If SDF or MSDF baking at startup becomes noticeable, serialize the pre-baked atlas PNG and glyph table as an application asset without changing the runtime interface.
- Because [textures.fpas](../../../src/fpas/std/graphics/vulkan/textures.fpas) uploads whole textures only, avoid re-uploading the atlas every frame. Bake the configured glyph set once during renderer setup.

## Tests

- Verify AA coverage symmetry and empty interiors on test contours (`O`, `H`, `ä`).
- Verify shelf packing produces non-overlapping rectangles within atlas bounds and leaves the solid white texel intact.
- For SDF or MSDF, verify the `0.5` contour crosses the geometric edge within sub-pixel tolerance.
