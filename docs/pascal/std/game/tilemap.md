# Tile maps

Use `Std.Game.Tilemap` for square and hexagonal maps. Keep positions, routes and building footprints in logical cells.
A [projection](projection.md) maps those cells to world pixels. A [board](regions.md) stores their layers in resident regions.
You can use the grid and the projection without a board, a renderer or a window.

## Choose a grid

A `Cell` contains signed 32-bit coordinates `X` and `Y`. The default cell is (0, 0).
For a square grid, use column and row. For a hexagonal grid, use axial coordinates q and r.
`Grid.First` and `Grid.Last` give the inclusive bounds on both axes.
The axial rectangle projects to a parallelogram of hexagons.

| `Grid.Kind` | Neighbors in order, as offsets | Distance on open ground |
| --- | --- | --- |
| `Topology.Square` (default) | (1, 0), (0, 1), (−1, 0), (0, −1) | Manhattan, the sum of the absolute coordinate differences |
| `Topology.Diagonal` | (1, 0), (1, 1), (0, 1), (−1, 1), (−1, 0), (−1, −1), (0, −1), (1, −1) | Chebyshev, the larger absolute difference |
| `Topology.Hexagonal` | (1, 0), (0, 1), (−1, 1), (−1, 0), (0, −1), (1, −1) | The largest absolute difference across q, r and s, where s = −q − r |

Use `Grid.IsValid()` to check the bounds. Use `Grid.Contains(Position)` to check a cell.
`Grid.Neighbors(Position)` omits outside cells and returns an empty array for an outside position.
It preserves the listed order at boundaries. `Grid.Distance(A, B)` uses the topology alone.
It counts each edge and each enabled diagonal as one step. The game supplies terrain costs and passability rules.

## Count steps

Save this program as `axial.fpas` and run `fpas run axial.fpas`.

```pascal run
program Axial;

uses Std.Console as Console;
uses Std.Game.Tilemap as T;

begin
  const Grid: T.Grid := T.Grid(
    First := T.Cell(X := -4, Y := -4),
    Last := T.Cell(X := 4, Y := 4), Kind := T.Topology.Hexagonal
  );
  const FromCell: T.Cell := T.Cell(X := -1);
  const ToCell: T.Cell := T.Cell(X := 2, Y := -2);
  Console.WriteLn($"Neighbors {Grid.Neighbors(FromCell).Length()}");
  Console.WriteLn($"Steps {Grid.Distance(FromCell,ToCell)}");
end;

end program;

```

```text stdout
Neighbors 6
Steps 3
```

## Keep cell identity stable

`Position.Id()` maps the full coordinate pair to a signed 64-bit integer.
IDs increase by row, then by column. They stay the same across projection changes, camera motion and region eviction.
An ID identifies a cell within a board. If your game has multiple boards, keep the board identity with the ID.

`Position.Shift(Offset)` returns `None` if either sum would exceed the coordinate range.
Check the returned cell against the grid before you use it.
A route can store an array of cells. Project each cell when you draw the route.

- [Project a cell and pick the displayed grid](projection.md).
- [Store layers, manage regions and place objects](regions.md).
- [Run Lantern Isles](isles.md) to switch between two views of each island.

[Public API](../../../../src/fpas/std/game/tilemap.fpas) · [Cells and neighbors](../../../../src/fpas/std/game/tilemap/cells.fpas) · [Tests](testing.md)
