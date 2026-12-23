# Project and select map cells

Use `Std.Game.Tilemap.Projection` to draw a [logical grid](tilemap.md) in world pixels.
Each projection contains a grid, a shape, a size and an origin.
`Origin` is the world center of cell (0, 0). The default is pixel (0, 0).

## Choose a shape

Use even values from 2 through 16384 for `Width` and `Height`. The defaults are 64 and 32.
Each origin coordinate must lie between −2⁴⁶ and 2⁴⁶ inclusive.
Call `Projection.IsValid()` before drawing. The table gives center offsets from the origin for a tile of width W and height H.

| `Style` | Grid | Horizontal offset | Vertical offset |
| --- | --- | --- | --- |
| `Shape.Orthogonal` (default) | Square or diagonal | column × W | row × H |
| `Shape.Isometric` | Square or diagonal | (column − row) × W / 2 | (column + row) × H / 2 |
| `Shape.Pointy` | Hexagonal, H divisible by four | (2q + r) × W / 2 | 3r × H / 4 |
| `Shape.Flat` | Hexagonal, W divisible by four | 3q × W / 4 | (q + 2r) × H / 2 |

`Project(Position)` requires a valid projection and an included cell. It returns a 64-bit [world point](../graphics/coordinates.md).
Apply the [camera](camera2d.md) after projection. Check the coordinate range before converting a distant point to a sprite rectangle.
Changing the style within a grid leaves the cells, neighbor order, distances and stored routes intact.

## Resolve edges

`Covers(Position, Pixel)` checks the closed outline of a cell. It includes shared edges and vertices.
For pointy hexagons, the side vertices lie a quarter of the height above and below the center.
For flat hexagons, the top and bottom vertices lie a quarter of the width to either side.

`Pick(Pixel)` inverts the projection once. It checks up to four nearby cells against their outlines.
If multiple cells include the point, the smallest [cell ID](tilemap.md#keep-cell-identity-stable) inside the grid wins.
An outside pixel or an invalid projection returns `None`. This rule also applies on the outer edge of a finite map.

Save this program as `diamonds.fpas` and run `fpas run diamonds.fpas`.
Pixel (16, 8) belongs to the edge between cells (0, 0) and (1, 0).

```pascal run
program Diamonds;

uses Std.Console as Console;
uses Std.Game.Tilemap as T;
uses Std.Graphics as G;

begin
  const Grid: T.Grid := T.Grid(First := T.Cell(X := -4, Y := -4), Last := T.Cell(X := 4, Y := 4));
  const Map: T.Projection := T.Projection(
    Grid := Grid,
    Style := T.Shape.Isometric,
    Width := 64,
    Height := 32
  );
  const Pixel: G.Point := Map.Project(T.Cell(X := 2, Y := -1));
  const Hit: T.Cell := Map.Pick(Pixel).Unwrap();
  const Edge: T.Cell := Map.Pick(G.Point(X := 16, Y := 8)).Unwrap();
  Console.WriteLn($"Center {Pixel.X} {Pixel.Y}");
  Console.WriteLn($"Cell {Hit.X} {Hit.Y}");
  Console.WriteLn($"Shared edge {Edge.X} {Edge.Y}");
end;

end program;

```

```text stdout
Center 96 16
Cell 2 -1
Shared edge 0 0
```

## Select a displayed cell

1. Set [`Scene.Map`](scene2d.md#use-the-displayed-frame) to `Some(Map)`. Use the same projection to position the playfield sprites.
2. Get the last accepted `Display` from the [desktop context](desktop.md#route-input). Ignore a pointer event if no display exists.
3. Call `Display.Hit(X, Y)` first. Handle a HUD hit before the map.
4. Pass the original drawable coordinates to `Display.PickCell(X, Y)`.
   It removes the viewport scale, crop offset and saved playfield transform before calling `Map.Pick`.
5. If the result is `Some(Position)`, send that logical cell to the simulation.
   If a command can change maps, also send the identity of the displayed board.

A missing projection, a margin or a point outside the projected map gives `None`.
A deferred frame retains the last displayed projection with its camera and HUD.
A cell can belong to the map while its [region](regions.md) is absent.
Use `Board.Read(Position)` to distinguish an unloaded cell from an occupied cell.

[Projection source](../../../../src/fpas/std/game/tilemap/projections.fpas) · [Lantern Isles](isles.md) · [Tests](testing.md)
