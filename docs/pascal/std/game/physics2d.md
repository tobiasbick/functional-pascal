# Movement and collisions

Use `Std.Game.Physics2D` to move a rectangular body through static platforms and tiles.
Call `World.Step` once per [simulation tick](../game.md). Use `World.Inspect` to check the start position before the first tick.
The same world can serve several independent actors. Actors do not push each other.

## Land and jump

Save this program as `jump.fpas`. Run `fpas run jump.fpas`.

```pascal run
program Jump;

uses Std.Console as Console;
uses Std.Game.Physics2D as P;

begin
  const Floor: P.Platform := P.Platform(
    Id := 7, Bounds := P.Box(Y := 16, Width := 48, Height := 1)
  );
  const World: P.World := P.World.Create(
    P.Settings(Gravity := 2, Platforms := [Floor])
  ).Unwrap();
  const Start: P.Body := P.Body(
    Bounds := P.Box(X := 8, Width := 4, Height := 6), Velocity := P.Vector(X := 3, Y := 15)
  );

  const Landing: P.Motion := World.Step(Start).Unwrap();
  var Actor: P.Body := Landing.Body;
  Console.WriteLn($"Landed at {Actor.Bounds.X},{Actor.Bounds.Y}");
  if Landing.Touches(P.Side.Floor) then
    Actor.Velocity.Y := -8;
  end if;

  const Next: P.Motion := World.Step(Actor).Unwrap();
  Console.WriteLn($"Jumped to {Next.Body.Bounds.X},{Next.Body.Bounds.Y}");
end;

end program;

```

```text stdout
Landed at 11,10
Jumped to 14,4
```

The body starts with its feet at 6. Gravity increases the downward speed to 17.
The feet reach the platform at 10/17 of the tick. The bottom edge stops at 16. The body travels all three horizontal units.
On the next tick, gravity changes the jump velocity from −8 to −6.

## Choose the units

- Use signed 64-bit world coordinates for the top left of a `Box`. Positive X points right. Positive Y points down.
- Use positive 32-bit values for `Width` and `Height`. `Right()` and `Bottom()` return the exclusive edges.
  Check `IsValid()` before you use these methods. `Overlaps` requires positive shared area. A shared edge is safe.
- Use a `Vector` of signed 32-bit velocities in world units per tick. Both components default to zero.
  `Settings.Gravity` changes the vertical velocity once per tick. The default is zero.
- For motion smaller than one pixel, use several world units per pixel. Round only when you draw the frame.
  [Night Mail](jump.md) uses eight units per pixel and 60 ticks per second.

Keep the body in the game model. Select the [animation frame](animation.md), pivot and [camera](camera2d.md) in the view.
A different sprite, zoom or layer speed must leave the simulation unchanged.

## Configure the surfaces

Call `World.Create` with `Settings`. Both `Platforms` and `Tiles` are optional.
Each `Platform` needs a unique signed 64-bit `Id` and valid `Bounds`. IDs need not follow insertion order.

| Surface | Behavior |
| --- | --- |
| `Surface.Solid` (default) | Block entry from all four sides. Reject a body that starts inside the rectangle. |
| `Surface.OneWay` | Block a descent if the feet start at or above the top face. Allow upward motion, side entry and departure from inside. |

Use `Inspect(Actor)` to return the same body, no impacts and the adjacent faces.
Use `Step(Actor)` to apply gravity, check the full displacement and return the new body.
Save the returned `Motion` for the next tick. To jump, check `Touches(Side.Floor)` and set a negative vertical velocity on a press.
The application chooses the jump speed and assigns horizontal velocity.

## Read the result

| Member of `Motion` | Use |
| --- | --- |
| `Body` | The final bounds and velocity. Each stop sets only the blocked component to zero. The other component continues. |
| `Impacts` | All stops during this tick, in time order. `Impact.Distance / Impact.Speed` gives the time from the start as an exact fraction. |
| `Contacts` | Adjacent faces with positive shared length at the end of the tick. A corner alone gives no contact. |
| `Touches(Face)` | Check the final contacts on `Side.Floor`, `Ceiling`, `Left` or `Right` relative to the body. |

A `Contact` gives the body side, surface kind and `Other`. Match `Source.Platform(Id)` or `Source.Tile(Position)`.
Platform IDs and tile coordinates have separate identities.
A stationary body can have a contact without an impact. An upward pass through a one-way top gives no floor contact.

Gravity can cause a stop at time zero on every supported tick.
For one landing effect, compare the previous floor contact with the new one.
A body can land and slide off a ledge in the same tick. The impact remains in the list, but the floor contact ends.

## Resolve simultaneous hits

The solver tests the whole path, including the end of the tick. It compares times with integer products.
It never rounds the position on the free axis at an intermediate hit.

1. Choose the earliest entry. At the same time, prefer a face with shared length over a corner.
   This lets the body slide across seams in a wall or floor.
2. Resolve a vertical stop before an equally early horizontal stop. At an isolated corner, stop vertically only if both axes enter.
   A motion along an edge or away from a corner stays free.
3. Keep all surfaces that cause the same stop. Order platforms by ID, then tiles by row and column.
4. Hold the blocked coordinate at the face. Check the remaining axis from the time of the stop.
   Each axis can stop once. The final contacts use the same platform and tile order, independent of impact time.

## Use solid tiles

Pass a [board](regions.md) snapshot in `Settings.Tiles`. Use a square or diagonal grid.
`OriginX` and `OriginY` give the top left of cell (0, 0). Both default to zero.
`TileLayer.Bounds(Position)` gives the physical box for any cell in the grid, including a cell in an unloaded region.
The [drawing projection](projection.md) has its own origin. To draw rectangular tiles, align their centers with the physical boxes.

Save this program as `barrier.fpas`. Run `fpas run barrier.fpas`.

```pascal run
program Barrier;

uses Std.Console as Console;
uses Std.Game.Physics2D as P;
uses Std.Game.Tilemap as T;

function Terrain(Position: T.Cell): int64;
begin
  return if Position.X = 1 then
    9
  else
    0
  end if;
end function;

function Classify(Position: T.Cell; Tile: T.Tile): option of P.Surface;
begin
  if (Position.Y = 0) and (Tile.Terrain = 9) then
    return Some(P.Surface.Solid);
  end if;

  return None;
end function;

begin
  const Grid: T.Grid := T.Grid(First := T.Cell(X := -1), Last := T.Cell(X := 2));
  var Board: T.Board := T.Board.Open(T.Settings(Grid := Grid, Side := 4)).Unwrap();
  discard T.Load(var Board, T.Cell(X := -1), Terrain).Unwrap();
  discard T.Load(var Board, T.Cell(), Terrain).Unwrap();

  const Layer: P.TileLayer := P.TileLayer(
    Board := Board, Width := 16, Height := 16, Classify := Classify
  );
  const World: P.World := P.World.Create(P.Settings(Tiles := Some(Layer))).Unwrap();
  const Actor: P.Body := P.Body(
    Bounds := P.Box(X := -8, Y := 4, Width := 4, Height := 8), Velocity := P.Vector(X := 64)
  );
  const Stop: P.Motion := World.Step(Actor).Unwrap();
  Console.WriteLn($"Left {Stop.Body.Bounds.X} right {Stop.Body.Bounds.Right()}");
end;

end program;

```

```text stdout
Left 12 right 16
```

`Classify` receives the position and all three [tile layers](regions.md).
Return `None` for a passable cell or `Some` with the required surface. Use the same rule for each replay.
Create a new world after you edit the board, load a region or change a platform. An older world keeps its snapshot.

The query includes all cells that touch the rectangle around the start and the free end position.
It includes both sides of each shared edge, even if an earlier hit stops the body.
The query clips to the grid. Space outside the grid is open. Add platforms if you need boundary walls.

## Handle failures

The examples use known inputs. For game data, handle `Error(Problem)` and keep the previous state.

| `PhysicsError` | Recovery |
| --- | --- |
| `InvalidBody`, `InvalidPlatform(Id)` | Check dimensions and exclusive edges with `Box.IsValid()`. |
| `DuplicateId(Id)` | Give each platform a distinct ID. |
| `InvalidLayer` | Check `TileLayer.IsValid()`. Use positive tile dimensions and a positive cell limit. All grid edges must fit in signed 64-bit coordinates. Hexagons require different collision geometry. |
| `CellLimit(Limit)` | The query exceeds `MaxCells`, which defaults to 4096. Reduce travel or increase the budget. The check precedes all tile reads. |
| `Tile(Cause)` | For `TileError.Missing(Key)`, load the indicated region, create a new world and retry the same tick. |
| `Overlap(Other)` | Select a starting position outside this solid. Use `Inspect` before accepting a spawn or a map edit. |
| `Overflow` | Keep the velocity after gravity in the signed 32-bit range. All edges after free travel must fit in signed 64-bit coordinates, even if a collision would stop the body. |

## Source and checks

The [public unit](../../../../src/fpas/std/game/physics2d.fpas) validates the settings and starts each query.
The [model](../../../../src/fpas/std/game/physics2d/model.fpas) defines the shapes, motion and errors.
The [field](../../../../src/fpas/std/game/physics2d/field.fpas) selects the platforms and cells.
The [sweep](../../../../src/fpas/std/game/physics2d/sweep.fpas) orders face crossings.
The [solver](../../../../src/fpas/std/game/physics2d/solver.fpas) stops each blocked axis and reports the final contacts.

[Run the collision tests](testing.md#check-movement-and-collisions) · [Play the delivery route](jump.md)
