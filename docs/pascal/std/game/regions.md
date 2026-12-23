# Regions and building placement

A `Std.Game.Tilemap.Board` stores the loaded parts of a [grid](tilemap.md).
It keeps three independent layers per cell. A board contains no graphics handles.
The host supplies new terrain, decides which regions to keep and retains snapshots that it needs later.

## Set a region budget

Call `Board.Open(Settings)` with a valid grid. The new board has no resident regions.
`Settings.Side` sets the number of cells per axis in one region. The default is 32. The supported range is 1 through 256.
`Settings.Capacity` sets a positive limit on resident regions. The default is 64.
At most `Capacity × Side × Side` tile slots can be resident. Retained copies and host snapshots use additional storage.

`Settings.Locate(Position)` returns an `Address`. Its `Key` is a signed region coordinate.
Its `Local` cell starts at zero on each axis. Division rounds down on both axes.
With side 32, cell (−1, −33) has key (−1, −2) and local cell (31, 31).
Use `Settings.Includes(Key)` to check whether a region intersects the map.

| Operation | Result |
| --- | --- |
| `Board.Config()`, `Board.Count()`, `Board.Keys()` | Settings, resident count and keys in row and column order |
| `Load(var Board, Key, Terrain)` | A new region. The callback receives absolute in-bounds cells in row order and returns terrain IDs. |
| `Board.Snapshot(Key)` | A copy of the resident region, or `None` |
| `Unload(var Board, Key)` | The complete region removed from the board |
| `Restore(var Board, Block)` | The saved block after the board checks its layout and shared objects |
| `Block.Key()`, `Block.Revision()`, `Block.Read(Position)` | Region coordinates, edit count and the tile at an absolute cell, or `None` outside the saved cells |

A full board rejects a load before calling the generator. Save and unload an inactive region before retrying.
A snapshot keeps its layers and revision across an unload. Restore it to a board with the same grid and side.
The new capacity can differ. The host chooses the authoritative snapshot and the persistent file format.

A resident part of a building keeps its entire footprint. Two snapshots can conflict even if the overlap lies in an unloaded region.
If buildings in regions (−1, 0) and (1, 0) both claim cell (0, 0), the second restore fails before you load region (0, 0).
Restore matching parts of the building before you remove it.

To compare two load orders, compare `Board.Keys()` and each `Board.Snapshot(Key)`.
The internal [dictionary](../../language/types/dictionaries.md) retains insertion order.

## Edit cell layers

Call `Board.Read(Position)` to get a `Tile` or a `TileError`.

| Layer | Contents | Change |
| --- | --- | --- |
| `Terrain` | Game-defined integer terrain ID | `SetLayer(var Board, Position, Layer.Terrain(Id))` |
| `Object` | Optional occupant shared by all cells of a footprint | `Place` or `Remove` |
| `Overlay` | Optional game-defined marker or path ID | `SetLayer(var Board, Position, Layer.Overlay(Some(Id)))`. Pass `Layer.Overlay(None)` to clear it. |

`SetLayer` returns `Ok(false)` when the selected value already matches.
Each change increments the revision of each affected region once.
A failed operation leaves the cells and revisions unchanged.

## Place across a boundary

1. Call `Footprint.At(Anchor, Offsets)` with 1 through 4096 distinct offsets. Include (0, 0) once.
   Use [axial offsets](tilemap.md#choose-a-grid) on a hex grid.
2. Draw the preview from `Area.Cells()`. These absolute cells follow cell ID order.
3. Check `Board.Preview(Area)`. A result of `None` means every cell is inside the map, resident and free.
   Apply game rules such as allowed terrain separately.
4. Pass the same footprint and an object type to `Place(var Board, Area, Kind)`.
   Placement checks every cell again. It returns an `Occupant` with that `Kind` and `Area`.
   Its `Id()` is the ID of `Area.Anchor()`.
5. Call `Remove(var Board, Position)` at any occupied member to remove the entire object.
   Terrain and overlays stay in place.

Save this program as `storehouse.fpas` and run `fpas run storehouse.fpas`.

```pascal run
program Storehouse;

uses Std.Console as Console;
uses Std.Game.Tilemap as T;

function Land(Position: T.Cell): int64;
begin
  return if Position.X < 0 then
    1
  else
    2
  end if;
end function;

begin
  const Grid: T.Grid := T.Grid(First := T.Cell(X := -32), Last := T.Cell(X := 31, Y := 31));
  var Board: T.Board := T.Board.Open(T.Settings(Grid := Grid, Capacity := 2)).Unwrap();
  const West: T.Cell := T.Cell(X := -1);
  discard T.Load(var Board, West, Land).Unwrap();
  discard T.Load(var Board, T.Cell(), Land).Unwrap();
  discard T.SetLayer(var Board, West, T.Layer.Overlay(Some(5))).Unwrap();

  const Site: T.Footprint := T.Footprint.At(West, [T.Cell(), T.Cell(X := 1)]).Unwrap();
  if Board.Preview(Site) is None then
    const House: T.Occupant := T.Place(var Board, Site, 9).Unwrap();
    Console.WriteLn($"Building {House.Kind} covers {House.Area.Cells().Length()} cells");
    const Saved: T.Region := T.Unload(var Board, West).Unwrap();
    Console.WriteLn($"Resident {Board.Count()}");
    discard T.Restore(var Board, Saved).Unwrap();
    discard T.Remove(var Board, T.Cell()).Unwrap();
    const Tile: T.Tile := Board.Read(West).Unwrap();
    Console.WriteLn($"Terrain {Tile.Terrain} overlay {Tile.Overlay.Unwrap()}");
  end if;
end;

end program;

```

```text stdout
Building 9 covers 2 cells
Resident 1
Terrain 1 overlay 5
```

## Handle rejected operations

| `TileError` | Recovery |
| --- | --- |
| `InvalidSettings` | Check the grid bounds, region side and capacity. |
| `Outside(Position)`, `OutsideRegion(Key)` | Choose a cell or region inside the map. |
| `Missing(Key)` | Load or restore the requested region. Retry the complete operation. |
| `Resident(Key)`, `Capacity` | Reuse a resident region or free a slot. |
| `Incompatible` | Use a snapshot from the same grid with the same region side. |
| `Conflict(Position)` | Restore matching parts of the building. A new empty region cannot replace a saved occupied part. |
| `InvalidFootprint`, `Overflow`, `Duplicate(Position)` | Check the count, anchor, translated coordinates and uniqueness. |
| `Occupied(Position)`, `Empty(Position)` | Refresh the placement preview or removal target. |
| `RevisionLimit(Key)` | Stop editing the region before its signed revision would overflow. |

[Partition](../../../../src/fpas/std/game/tilemap/partition.fpas) · [Snapshots](../../../../src/fpas/std/game/tilemap/regions.fpas) · [Footprints](../../../../src/fpas/std/game/tilemap/footprints.fpas) · [Errors](../../../../src/fpas/std/game/tilemap/errors.fpas) · [Board operations](../../../../src/fpas/std/game/tilemap.fpas) · [Tests](testing.md)
