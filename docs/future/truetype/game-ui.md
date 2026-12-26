# Game UI integration

Phase 3 of the [TrueType plan](README.md) connects a [generated atlas](rasterizer.md) to the existing proportional text path.
[Game controls and text](../../pascal/std/game/ui.md) describes the implemented UI.

## Existing contracts

| Owner | Behavior to preserve |
| --- | --- |
| [Skin](../../../src/fpas/std/game/ui/skin.fpas) and [Theme](../../../src/fpas/std/game/ui/model.fpas) | `Theme.Typeface` already selects an optional proportional glyph table. |
| [Geometry](../../../src/fpas/std/game/ui/geometry.fpas) | Title bars already use `LineHeight + 12` with a typeface and `8 * Scale + 8` otherwise. |
| [Paint](../../../src/fpas/std/game/ui/paint.fpas) and [Ink](../../../src/fpas/std/game/ui/ink.fpas) | Controls and tooltips already measure and draw proportional text. |
| [Bitmap](../../../src/fpas/std/game/ui/font.fpas) and [Desktop](../../../src/fpas/std/game/desktop.fpas) | The desktop reserves `Std.Game.Ui` for the 5×7 fallback and solid fills when controls are present. |

## Adapt the atlas

Extend `Ui.Typeface` and `Ui.Glyph`. Keep a single public proportional text model.
Put conversion in a game UI adapter that accepts the atlas and an application asset name.
Return a matching `Scene2D.Asset` and `Ui.Typeface` together.
Check source rectangles against the actual image dimensions. Reject empty, duplicate or reserved asset names before upload.

Keep the desktop bitmap upload and its [name collision test](../../../tests/fpas/std/game/ui/desktop.fpas).
Use an independent asset name for text. Leave file access and family selection to the application.
Require `RowHeight >= LineHeight` with a typeface. Keep the bitmap scale check for bitmap rows.

## Shared layout

1. Use one layout routine for `Typeface.Measure` and `Ink.WriteWithTypeface`. Define the baseline from the line top and ascent.
2. Convert the existing line-top `OffsetY` convention to signed baseline offsets. Add signed `OffsetX` and separate logical size from source size.
3. Resolve missing scalars through glyph 0. If it has no ink, use a visible replacement such as `?` when available.
4. Allow empty glyphs with advance and visible glyphs with zero advance. Preserve space advances without drawing a quad.
5. Apply pair adjustments before positioning each glyph. Accumulate fractional positions and round only final coordinates and measured extents.
6. Reset the pen and previous glyph at `#10`. Measure the widest line. Keep empty text at zero size.
7. Cull against the actual destination rectangle after offsets. A negative bearing can place ink inside the clip even when the pen lies outside.

Keep the 16,384-sprite overlay limit. Count visible glyphs, nine-slice pieces and other scene commands against the renderer budget.

## Pilot application

The [pilot theme](../../../apps/fpas-endless-game/src/endless/theme.fpas) uses a [hand-written glyph table](../../../apps/fpas-endless-game/src/endless/font.fpas)
and a [PNG atlas](../../../apps/fpas-endless-game/src/endless/assets.fpas).
The [menu](../../../apps/fpas-endless-game/src/endless/menu/view.fpas) already contains umlauts and `–10`.

1. Try an ordered list of local families during setup. Use [system lookup](loading.md) and reuse the result across frames.
   Start with Arial on Windows and DejaVu Sans on Linux. Neither family is required.
2. Bake printable ASCII, U+00A0..U+00FF and U+2013. Verify coverage of every visible menu character before accepting a face.
3. Replace the static font image and glyph table with the generated asset and metrics. Keep the nine-slice skin.
4. If no suitable face loads, omit the font asset and leave `Theme.Typeface` empty.
   Use ASCII substitutions only for bitmap display. Preserve the sign in `–10` as `-10`.
5. Update [asset and menu tests](../../../apps/fpas-endless-game/tests/menu.fpas) for both asset sets. Exercise the [4,096-command budget](../../../apps/fpas-endless-game/src/main.fpas).

## Verification

Extend the [proportional UI tests](../../../tests/fpas/std/game/ui/skin.fpas) with synthetic metrics.
Check fractional advances across long lines, kerning resets, negative bearings, fallback, clipping and measure-to-sprite agreement.
Keep [bitmap tests](../../../tests/fpas/std/game/ui/font.fpas) passing.
Test the pilot at 1280×720 and 1920×1080 with a local face and with empty search roots.
Verify button centering, title bars, tooltips, list rows and command counts.
