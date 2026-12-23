# Game UI integration

This plan covers using proportional TrueType fonts inside `Std.Game.Ui` and [fpas-endless-game](../../../apps/fpas-endless-game/src/main.fpas).
Return to the [TrueType overview](README.md) or read [Game controls and text](../../pascal/std/game/ui.md) for the implemented layout contract.

## Current coupling points

The implemented UI assumes one fixed 5×7 monospace font across five files:

| File | Fixed assumption |
| --- | --- |
| [font.fpas](../../../src/fpas/std/game/ui/font.fpas) | Hardcoded 96-glyph ASCII table, `5×7` glyph boxes, and `6×8 * Scale` advance. |
| [model.fpas](../../../src/fpas/std/game/ui/model.fpas) | `Theme.Scale` (`1..8`), `RowHeight >= 8 * Scale`, and no font handle or name. |
| [geometry.fpas](../../../src/fpas/std/game/ui/geometry.fpas) | `TitleBarHeight` returns `8 * Style.Scale + 8`. |
| [ink.fpas](../../../src/fpas/std/game/ui/ink.fpas) | Uses `Font.Bitmap.Measure` and emits `5 * Scale` × `7 * Scale` quads. |
| [desktop.fpas](../../../src/fpas/std/game/desktop.fpas) | Always appends `Ui.Bitmap.Atlas()` under the reserved name `'Std.Game.Ui'`. |

## Font abstraction

Introduce a device-free font metrics record in `Std.Game.Ui.Font` that both the 5×7 bitmap font and TrueType atlases satisfy:

- `AssetName: string` (matches the uploaded `S.Asset.Name`).
- `Solid: G.Rect` (1×1 opaque white texel for solid fills and borders).
- `LineHeight: int32`, `Ascent: int32`, and `Descent: int32` in logical pixels.
- `Glyphs: dict of char to GlyphMetric` (with `Source: G.Rect`, `OffsetX: int32`, `OffsetY: int32`, `Width: int32`, `Height: int32`, and `Advance: int32`).
- `Fallback: GlyphMetric` for unmapped Unicode scalars.
- Optional `Kerning` lookup keyed by `(Left: char, Right: char)`.
- `RenderMode` enum (`Bitmap`, `Alpha`, `Sdf`, `Msdf`) for phase 4 routing.

Convert the existing 5×7 bitmap font into the default instance of this record so existing applications such as Harbor Lights keep the same appearance and tests.

## Layout and painting updates

1. Add a `FontMetrics` or optional `Font` field to `Ui.Page` or `Ui.Theme` (validate non-empty `AssetName`, positive `LineHeight`, and valid `Solid` rect).
2. Replace `8 * Style.Scale` in `TitleBarHeight` and `Theme.IsValid` with `Font.LineHeight`.
3. Update `Measure(Text, Font)` to sum glyph `Advance` values plus optional kerning, track line width across `#10` breaks, and return `LineCount * LineHeight` for height.
4. Update `Ink.Write` to position each glyph at `(PenX + Glyph.OffsetX, BaselineY + Glyph.OffsetY)` with destination size `(Glyph.Width, Glyph.Height)`.
5. Clip and cull each quad against `Visible` using the same bounds logic in [ink.fpas](../../../src/fpas/std/game/ui/ink.fpas).
6. Handle multi-size UI (for example, heading vs body text) either by packing multiple sizes into one atlas or by allowing each control to select a font role.

Keep integer rounding on baseline and pen positions for phase 2 (AA alpha) so glyphs stay sharp on the pixel grid.

## Sprite budget

[ink.fpas](../../../src/fpas/std/game/ui/ink.fpas) limits each UI overlay to `16384` sprites, emitting one sprite per visible non-space character.
`apps/fpas-endless-game` sets `MaxCommands := 4096` in [main.fpas](../../../apps/fpas-endless-game/src/main.fpas#L69).

- For menus and short HUD text, one sprite per glyph fits inside `4096` commands.
- For large scrollable logs or dialogs, document the per-glyph command cost or add a raised limit in the game options.

## Desktop upload and fallback

- In [desktop.fpas](../../../src/fpas/std/game/desktop.fpas), upload `Ui.Bitmap.Atlas()` only when no custom UI font asset with the matching name is already supplied in `App.Assets`.
- Validate that every supplied UI font asset name exists in `App.Assets` before opening the window.
- Keep `Std.Game.Ui` independent of file I/O so applications can load fonts from disk, embed bytes, or fall back to the bitmap font in headless tests.

## Pilot verification in `fpas-endless-game`

1. Supply one cozy sans-serif or rounded `.ttf` font asset with a verified open license.
2. Bake ASCII and Latin-1 (`äöüÄÖÜß`) into a single atlas at the UI sizes needed by the start screen.
3. Replace ASCII substitutions (`waehlen`, `schliessen`, `Ueber`, `Foerster`, `Holzfaeller`, `naechsten`) in [view.fpas](../../../apps/fpas-endless-game/src/endless/menu/view.fpas) with proper German text.
4. Check alignment, button centering, dialog title bars, tooltips, and list rows at 1280×720 and a resized 1920×1080 window.
5. Keep `tests/menu.fpas` passing with deterministic layout assertions.
