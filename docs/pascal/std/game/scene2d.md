# 2D scenes

Use `Std.Game.Scene2D` to describe a world and a fixed heads-up display (HUD).
The [desktop loop](desktop.md) turns the scene into one [graphics frame](../graphics.md#draw-a-frame).
You can prepare the same description without opening a device.

## Name images once

1. Decode each [PNG atlas](../graphics/png.md) once when you load the application.
2. Put its unique, nonempty name and image in `Asset(Name := Name, Image := Image)`.
   The default `Filter` is `Std.Graphics.Filter.Nearest`. Set `Filter` to `Std.Graphics.Filter.Linear` for interpolation.
   The [texture filter](../graphics.md#supply-pixels) applies to all sprites and triangles that use this name.
   Use distance images only for sprites with linear filtering.
3. Supply the assets in `Desktop.Application.Assets`.
4. Refer to an image by name in each sprite. Select its texel rectangle directly or use a [pose](animation.md).

One renderer owns the live texture IDs. A resize reuses its uploads.
A new renderer uploads the images again and creates a new name table.
The table and its IDs stay outside the game model and replay.

## Bake light and shadow masks

Use [Std.Game.Scene2D.Effects](../../../../src/fpas/std/game/scene2d/effects.fpas) during asset loading.
`Bake` calls a CPU shading function at each normalized texel center.
Return linear RGBA values from zero to one. Each dimension can have 1 to 2048 pixels.

`Bloom` takes a linear sprite image, a brightness threshold from 0 to 254 and a radius from 1 to 128 texels.
It scales the luminance above the threshold by the source opacity.
Three horizontal and vertical filter passes spread the light into a white alpha mask.
Leave a margin of three radii around an emitter to avoid cutting off the glow.
Upload the mask once with linear filtering. Draw a tinted sprite with `Blend.Additive` over the light source.
The effect uses no screen readback. The rest of the scene and the HUD stay sharp.

## Place and order sprites

Set `Scene.Eye` to the [world camera](camera2d.md) and `Clear` to the background color.
Add world layers to `Layers`. Each layer has a distinct integer `Id`, optional `Scroll` factors and an `Items` array.

| Sprite field | Use |
| --- | --- |
| `Id` | Choose a stable integer within the layer. The HUD has its own IDs. |
| `Asset`, `Source` | Select a named image and a half-open texel rectangle within it. |
| `Destination` | Set the world position of the contact and the size in world pixels. |
| `Pivot` | Give the offset of the contact from the upper left in destination pixels. The default is zero. |
| `Ground` | Set an optional sorting row. The default is `Destination.Y`. |
| `RepeatX`, `RepeatY` | Repeat across either axis or both. Each period equals the corresponding destination span. |
| `FlipX`, `FlipY` | Mirror sampling while keeping the contact and bounds fixed. |
| `Shader` | Match the asset's `Image.Shader`. The default is `G.Shader.Sprite`. Use `G.Shader.Sdf` for signed distances. |
| `Tint`, `Blend`, `Clip` | Use the [quad settings](../graphics.md#draw-a-frame). The optional clip stays in grid pixels. |

The scene draws layers in ascending ID order. Within a layer it draws lower ground values first.
For equal ground values, the lower ID comes first. Texture names never affect this order.
For a building with an arch, assign separate IDs and ground rows to the rear wall and front arch.
An actor can pass between them. The renderer can combine adjacent compatible sprites.

`Sprite.Bounds()` uses the same placement rules as `Quad.Bounds()`.
A tall sprite can remain visible with its contact outside the viewport.
A repeated sprite starts at the tile that covers the first visible edge, including at negative coordinates.
The scene counts only visible copies after applying the crop and clip.
Each scaled destination span must fit within 16384 grid pixels.

Append fixed sprites to `Hud` in drawing order. The HUD uses grid pixels and ignores the camera.
Supply matching `Regions` in back-to-front order. Each region needs a distinct ID and a nonempty `Area`.

## Prepare a scene without a window

Save the following program as `planes.fpas`. Run `fpas run planes.fpas`.
The camera moves 100 world pixels. Both trees start at the same position.
The distant layer moves only 25 grid pixels. The example supplies a presentation report to test picking.

```pascal run
program Planes;

uses Std.Console as Console;
uses Std.Game.Camera2D as C;
uses Std.Game.Scene2D as S;
uses Std.Graphics as G;

begin
  const Box: G.Rect := G.Rect(Width := 12, Height := 24);
  const Tree: S.Sprite := S.Sprite(
    Id := 10, Asset := 'forest', Source := Box,
    Destination := G.Rect(X := 150, Y := 80, Width := 12, Height := 24),
    Pivot := G.Point(X := 6, Y := 24)
  );
  const World: S.Scene := S.Scene(
    Eye := C.Camera(X := 100.0),
    Layers := [
      S.Layer(Id := 2, Items := [Tree]),
      S.Layer(Id := 1, Scroll := C.Scroll(X := 0.25), Items := [Tree])
    ]
  );
  const View: G.Viewport := G.Fit(G.Grid(), 1280, 720, G.Camera()).Unwrap();
  const Batch: S.Batch := S.Prepare(World, View, 8).Unwrap();

  for Item: S.Sprite in Batch.Items do
    Console.WriteLn($'Contact {Item.Destination.X} left {Item.Bounds().Unwrap().X}');
  end for;
  const Report: G.Report := G.Report(Status := G.Status.Presented, View := Some(View));
  const Display: S.Display := S.Presented(None, Batch.Mapping, Report).Unwrap();
  Console.WriteLn($'World {Display.Pick(100, 160).Unwrap().X}');
end;

end program;

```

```text stdout
Contact 125 left 119
Contact 50 left 44
World 150
```

## Use the displayed frame

The desktop host calls `Prepare(Picture, View, Limit)` with a neutral [viewport](../graphics/coordinates.md).
The result contains ordered grid sprites, triangles, the clear color and the matching `Layout`.
The limit applies to visible sprite copies. The backing list also limits this count to `ArrayList.MaxLength`.
The [mesh](../graphics/vulkan/batches.md#triangle-lists) has its own vertex buffer.
The layout stores the playfield transform, each layer transform by ID, the optional map projection and the HUD regions.
For a tile map, set `Scene.Map` to `Some(Projection)` with the [projection](projection.md) used for its sprites.

For a custom renderer loop, supply a `Textures` dictionary of live uploads to `Frame(Batch, Live, Revision)`.
Submit the result with `Graphics.Draw`. The graphics camera stays at the origin with zoom one.
Call `Presented(Previous, Batch.Mapping, Report)` with the actual drawing report.
Only a presented frame with a viewport replaces the previous display.
A retry keeps the last viewport, transforms and regions together.

Use `Desktop.Context.Display` when you receive a pointer event. Before the first presentation, it is `None`.

1. Call `Display.Hit(X, Y)` for the frontmost HUD region. Handle a hit before routing world input.
2. Call `Display.Pick(X, Y)` for a playfield pixel or `Display.PickCell(X, Y)` for a map cell.
   Both take drawable coordinates. Ignore `None` in a margin. A cell also needs a displayed map and an in-bounds hit.
3. For an individual layer, use `Display.PickLayer(Id, X, Y)`. An unknown ID returns `None`.
4. Use `Display.Ear()` for the [listener](sound.md) at the center of the visible world.

## Handle scene errors

| Error | Check |
| --- | --- |
| `InvalidView` | Use a valid neutral viewport and a positive command limit that fits in `uint32`. |
| `InvalidCamera`, `InvalidClear` | Check the zoom, offsets and color channels. |
| `InvalidProjection` | Check that the [tile dimensions and shape](projection.md#choose-a-shape) fit the logical grid. |
| `DuplicateLayer(Id)`, `DuplicateSprite(Id)` | Assign distinct IDs at the indicated level. |
| `InvalidSprite(Id)`, `InvalidRegion(Id)` | Check the name, bounds, color, clip and HUD targets. |
| `InvalidAsset(Name)`, `MissingAsset(Name)` | Check the upload names and the assets of all visible sprites. |
| `CommandLimit(Limit)` | Reduce the number of visible copies or raise the renderer limit. The host rejects the whole frame before submission. |

## Draw and capture a scene

Use [Depth.Billboard](../../../../src/fpas/std/game/scene2d/depth.fpas) to place a sprite on a textured quad.
Set `Foot` to the ground position and `Part` to the order at equal positions. Paint projected shadows first.
`Depth.Composite` appends the faces and returns hit regions in the same order.

Use [Capture.Render](../../../../src/fpas/std/game/scene2d/capture.fpas) to render several scenes with one set of assets.
Supply the graphics settings, output size and all textures, including the bitmap atlas for game controls.
The call requires a Vulkan device. It returns one sRGB image per scene without opening a window.

[Scene source](../../../../src/fpas/std/game/scene2d.fpas) · [Placement and culling](../../../../src/fpas/std/game/scene2d/placement.fpas) · [Tests](testing.md)
