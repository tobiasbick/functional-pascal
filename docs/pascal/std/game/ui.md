# Game controls and text

Use `Std.Game.Ui` for a heads-up display (HUD), panels, tooltips, menus and dialogs in a [2D scene](scene2d.md).
The [desktop loop](desktop.md#connect-game-controls) draws the controls in the game window after the world and the existing HUD.
It sends [input](ui-input.md) to the controls first. A local change can request a frame without a simulation step.

Run [Harbor Lights](harbor.md) to drag cargo to a map cell or operate the controls with the keyboard.
See the [pause dialog](ui-input.md#pause-with-a-dialog) for a menu that stops the simulation until the player dismisses it.

## Try a button without a window

Save the program as `chartbutton.fpas` and run `fpas run chartbutton.fpas` with the [installed SDK](../../program-structure/build/bootstrap.md).
The program simulates one successful presentation. It sends a press and a release at drawable pixel (20, 16).
With a scale of two, this pixel selects grid position (10, 8).

```pascal run
program ChartButton;

uses Std.Console as Console;
uses Std.Game.Scene2D as S;
uses Std.Game.Ui as Ui;
uses Std.Graphics as G;
uses Std.Ui.Window as W;

begin
  const View: G.Viewport := G.Fit(
    G.Grid(Width := 160, Height := 90),
    320,
    180,
    G.Camera()
  ).Unwrap();
  const Guide: Ui.Control := Ui.Control(
    Id := 'guide', Kind := Ui.Kind.Button,
    Box := G.Rect(X := 8, Y := 6, Width := 48, Height := 16), Text := 'Guide'
  );
  var Owner: Ui.Session := Ui.Session.Start(Ui.State());

  const Page: Ui.Page := Ui.Page(Controls := [Guide]);
  const Layout: Ui.Layout := Ui.Arrange(Page, View, Owner.Snapshot()).Unwrap();
  const Scene: S.Scene := Ui.Draw(S.Scene(), Layout, Owner.Snapshot()).Unwrap();
  Console.WriteLn($'HUD sprites {Scene.Hud.Length()}');
  const Report: G.Report := G.Report(Status := G.Status.Presented, View := Some(View));
  if Ui.Present(var Owner, Layout, Report) then
    const Down: W.Event := W.Event(
      Kind := W.Kind.Button,
      Code := 1,
      Pressed := true,
      X := 20,
      Y := 16
    );
    discard Ui.Route(var Owner, Down);
    const Up: Ui.Delivery := Ui.Route(
      var Owner, Down with
        Pressed := false;
      end with
    );
    if Up.Message is Some(Ui.Signal.Activate('guide')) then
      Console.WriteLn('Open the guide');
    end if;
  end if;

  Ui.Close(var Owner);
end;

end program;

```

```text stdout
HUD sprites 7
Open the guide
```

The seven sprites draw the border, the face and the five letters.
In a real window, pass the report from the renderer to `Present`. [Desktop.Run](desktop.md) does this for you.

## Describe the page

Return a `Page` from the [view callback](ui-input.md#bind-controls-to-a-game). Put the controls in `Page.Controls` in drawing order.
Give each `Control` a stable, unique, nonempty string `Id`. Omit a control to hide it.
Use the same ID when the control returns to keep its selection and scroll offset.

Set `Page.MaxSprites` to a positive budget for the visible sprites that the controls add.
The default is 16384. Existing HUD sprites do not count against this budget.
For a larger page, set `MaxSprites` and allow enough commands for the whole scene in `Graphics.MaxCommands`.
If drawing a complete page would exceed the budget, `Draw` returns `UiError.TooLarge`.

| `Kind` | Content and behavior |
| --- | --- |
| `Label` | Draw `Text`. A pointer can reach the control or map behind it. |
| `Panel` | Group and clip children. The panel covers the map even between its children. |
| `Button` | Show `Text` and send `Activate` on a valid release or keyboard activation. |
| `Menu` | Show command names in `Rows`. Highlight the focused command. Send `Choose` on confirmation. |
| `List` | Show `Rows` and keep the selected row visible as a highlight when focus moves. |
| `Scroll` | Show part of a vertical group. Use `Extent` for the full content height. |
| `Dialog` | Place a tint over the previous controls and the scene. Limit input to the dialog and its children. Set `Draggable := true` to drag it. |
| `Window` | Place a non-modal floating container with a title bar. Multiple windows stay open with Z-order, optional `Draggable` and `Closable` flags. |
| `Item` | Select with a click or the keyboard. Drag to a slot or the map. |
| `Slot` | Accept a dropped item. The application decides whether the transfer is valid. |

Set `Enabled` to false to disable a control and its descendants. A disabled control still covers the map.
Use `Highlight` to emphasize a label, button or item. Set `Tip` on a pointer target to show help at the pointer.
The tip stays within the crop and cannot receive input.
Skinned tooltips and drag labels use the dialog frame. They reserve space for its fixed borders before the crop limit applies.

### Position controls

Use a neutral [viewport](../graphics.md) with `Graphics.Camera()`. Express `Box` in logical grid pixels.
Root controls use `View.Crop` as their parent. A child names a preceding panel, dialog or scroll area in `Parent`.
The parent insets its content by `Padding` on all sides. Each child inherits the intersection of all ancestor clips.

- With `Flow.Free`, set `Horizontal` and `Vertical` independently.
  `Align.Start` measures an offset from the near edge. `Center` adds the offset to the centered position.
  `EndEdge` measures an inset from the far edge.
- With `Flow.Row`, each child starts after the previous width and the parent `Gap`. `Box.X` adds space before that child.
  `Flow.Column` uses the height, gap and `Box.Y`. The other axis still uses its anchor.
- Set `Extent` on a scroll area to include the full content. The offset starts at zero.
  The highest offset is the excess of `Extent` over the inner height, or zero when all children fit.
  When a scroll bar fits, the layout reserves its strip before clipping the child controls.
- For a list or menu, set `Rows` in display order. Indices start at zero.
  Leave `Selected` at `None` for local selection. Supply `Some(Index)` to show a selection from the game model.
  The selection takes effect when the frame reaches the display.

`Arrange(Page, View, Local)` returns a `Layout`. `Order` lists its IDs from back to front.
Read `Nodes[Id].Box` for the whole rectangle and `Clip` for its visible part.
`Row`, `Offset` and `Limit` hold the effective selection, scroll position and maximum offset.
`Row` is −1 for a control without selectable rows. Use [the displayed layout](ui-input.md#use-the-displayed-layout) for input.

## Add illustrations to controls

Set `Control.Art` to an `Icon` for a button or label.
Supply the name of a sprite asset and a source rectangle in texels.
A positive `Size` draws a square icon in grid pixels. Zero fills the available box.
Set `Above` to put the caption below the icon. Otherwise, the caption appears to its right.
Use `Tint` for color and opacity. The control clips the image and counts it against the page sprite budget.
Labels let pointer events reach the scene, including when a label shows a placement preview.

Use `Control.Backdrop` to fill a control with an illustration. The foreground icon and text remain separate.
Use `Control.TextPercent` to scale the text between 50 and 300 percent. The default is 100.

## Measure and draw text

Use `Page.Theme` to set the colors, the optional nine-slice `Skin` and the optional proportional `Typeface`.
Set `Transparent := true` on a panel to group controls without a background.
Set `RowHeight` to at least one line of the selected font and at most 16384. The default is 16.
Set `WheelStep` from 1 through 16384. The default is 16.

### Use the bitmap

Leave `Theme.Typeface` at `None`. Choose an integer `Scale` from 1 through 8. The default is 1.
The minimum row height is `8 * Scale`. A title bar adds 8 pixels to this height.
`Bitmap.Measure(Text, Scale)` returns the maximum line width in `X` and the full height in `Y`.
An empty string measures (0, 0). Each character occupies a 6 × 8 cell times the integer scale.
A space advances one cell. A line feed (`#10`) starts another line. A final line feed adds an empty line.
Long lines stop at the clip. Insert line feeds to control line breaks.

`Bitmap.Glyph(Letter)` returns a 5 × 7 source rectangle.
The atlas contains printable ASCII characters from 32 through 126 and one fallback image for each other Unicode scalar.
`Bitmap.Atlas()` returns a 96 × 48 RGBA image with white ink, transparent gaps and one solid white pixel.
The pixel supplies solid fills, borders and the shade behind a dialog. The bitmap asset uses nearest sampling.

### Use a TrueType atlas

1. Select a face and [bake a glyph page](../graphics/truetype.md#bake-a-glyph-page) during setup.
   Include spaces, punctuation and the characters in titles, tips and list rows.
2. Call `Ui.FromAtlas(Page, 'letters')`. On success, the returned `Ui.FontAsset` pairs the image with its metrics.
   Its [scene asset](scene2d.md#name-images-once) selects linear sampling for coverage and [distance fields](../graphics/truetype.md#scale-text-with-a-distance-field).
   The typeface uses the image's shader for glyphs. Fills, skins and bitmap text keep the sprite shader.
   Use a unique nonempty name for each texture. Reserve `Std.Game.Ui` for the bitmap.
3. Add `Font.Asset` to the [desktop assets](desktop.md#connect-game-controls) once.
   Set `Theme.Typeface := Some(Font.Typeface)`. Keep the same choice across frames.
   If setup fails, omit the font asset and use the bitmap.
4. Choose `RowHeight` at least as large as `Font.Typeface.LineHeight`.
   A title bar uses `LineHeight + 12`. The bitmap scale has no effect on proportional text.

`Typeface.Measure(Text)` and `Draw` use the same positions. Labels, buttons, title bars, tips and rows follow these rules.

- `GlyphId(Letter)` uses `Scalars` to find an entry in `Glyphs`. A missing scalar uses glyph zero.
  If glyph zero has no ink, a visible question mark takes its place when available.
- `AdvanceOf(Letter)` gives the advance before kerning. Add the adjustment in `Pairs` for the previous and current glyph IDs before placing each glyph.
  Use `Ui.GlyphPair` for the key. Keep fractional advances and round only the final positions and measured width.
- The baseline is the line top plus `Ascent`. Add `OffsetX` to the pen and `OffsetY` to the baseline. Positive Y points down.
  `Source` selects atlas texels. `Width` and `Height` describe the destination in logical pixels.
  For a distance field, the destination includes the spread. The advance and line height stay the same.
  Clipping uses the displaced destination, so ink can extend to the left of the pen.
- Spaces and empty glyphs advance without a sprite. A visible glyph can have zero advance.
  A line feed resets both the pen and the previous glyph. The width is the widest line advance.
  The height includes a final empty line after a line feed. Empty text measures (0, 0).

## Prepare a frame

1. Call `Arrange` and then `Draw(World, Screen, Local)` with the same local snapshot.
   The returned scene includes the UI sprites after the existing HUD. World zoom and parallax leave these sprites in screen coordinates.
2. With a custom renderer, upload `Bitmap.Atlas()` once under its asset name `Std.Game.Ui`.
   Reserve that name for the UI. The desktop loop adds the asset when you supply `Controls`.
   Use [`UploadWithFilter`](../graphics.md#supply-pixels) with each asset's image and filter.
3. Pass the scene through [scene preparation](scene2d.md). Count the world, HUD and visible UI sprites in `Graphics.MaxCommands`.
4. Commit both the scene and the layout only after successful presentation. Keep the previous pair for a deferred frame.

## Handle invalid pages

| `UiError` | Check |
| --- | --- |
| `InvalidView` | Use a valid neutral viewport. Apply the world camera to the scene. |
| `InvalidTheme` | Check colors, scale, row height, wheel step and the skin and typeface names and metrics. |
| `InvalidTypeface` | Check the asset name, RGBA image, glyph references, pairs, metrics and source rectangles passed to `FromAtlas`. Each source must fit the image. |
| `InvalidId(Id)` | Supply a unique name for every control. |
| `InvalidParent(Id)` | Declare a container before the child. |
| `InvalidControl(Id)` | Check the box, icon, spacing, rows and selection. |
| `InvalidDialog(Id)` | Supply exactly the requested root dialog. Put only its descendants after it. |
| `TooLarge` | Limit each page to 1024 controls. Check the sprite budget in `Page.MaxSprites`. |

Use box dimensions from 1 through 16384 and offsets from −16384 through 16384.
Set `Gap` from 0 through 16384, `Padding` from 0 through 8192 and `Extent` from 0 through 1048576.
Leave room inside the padding. Lists and menus need a box at least 3 × 3 and accept up to 65536 rows.
Only lists and menus accept rows or an explicit selection. A selection must name an existing row.

`Window` emits `Signal.CloseWindow(Id)` when the player activates its close button.
Clicking any part of a `Window` brings it to the front.
Dragging a `Window` title bar or a `Draggable` `Dialog` updates `Local.Positions[Id]` and clamps it inside `View.Crop`.

[Public API](../../../../src/fpas/std/game/ui.fpas) · [Controls and themes](../../../../src/fpas/std/game/ui/model.fpas) ·
[Bounds](../../../../src/fpas/std/game/ui/bounds.fpas) · [Geometry](../../../../src/fpas/std/game/ui/geometry.fpas) · [Layout](../../../../src/fpas/std/game/ui/arrangement.fpas) ·
[Bitmap](../../../../src/fpas/std/game/ui/font.fpas) · [Skin](../../../../src/fpas/std/game/ui/skin.fpas) ·
[Atlas conversion](../../../../src/fpas/std/game/ui/atlas.fpas) · [Proportional text](../../../../src/fpas/std/game/ui/typography.fpas) ·
[Sprite generation](../../../../src/fpas/std/game/ui/ink.fpas) · [Painting](../../../../src/fpas/std/game/ui/paint.fpas) ·
[Skin tests](../../../../tests/fpas/std/game/ui/skin.fpas) · [Text tests](../../../../tests/fpas/std/game/ui/typography.fpas) · [Checks](testing.md#check-game-controls)
