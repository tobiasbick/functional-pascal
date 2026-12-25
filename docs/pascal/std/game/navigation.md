# Routes and movement ranges

Use `Std.Game.Navigation` with a [tile board](regions.md).
Call `Reachable` to highlight cells within a budget. Call `FindPath` to select a minimum-cost route.
Use `StepCost` to charge for one move. All three operations take the same movement rules.

## Try a detour

Save this program as `detour.fpas`. Run `fpas run detour.fpas` with the [installed SDK](../../program-structure/build/bootstrap.md).

```pascal run
program Detour;

uses Std.Console as Console;
uses Std.Game.Navigation as N;
uses Std.Game.Tilemap as T;

function Terrain(Position: T.Cell): int64;
begin
  return if Position = T.Cell(X := 1) then
    7
  else
    1
  end if;
end function;

function Open(Place: N.Location): boolean;
begin
  return (Place.Tile.Terrain > 0) and (Place.Tile.Object is None);
end function;

function Price(Origin: N.Location; Destination: N.Location): option of int32;
begin
  return Some(cast Destination.Tile.Terrain as int32);
end function;

begin
  const Start: T.Cell := T.Cell();
  const Goal: T.Cell := T.Cell(X := 2);
  const Grid: T.Grid := T.Grid(First := Start, Last := T.Cell(X := 2, Y := 1));
  var Board: T.Board := T.Board.Open(T.Settings(Grid := Grid)).Unwrap();
  discard T.Load(var Board, T.Cell(), Terrain).Unwrap();
  const Policy: N.Rules := N.Rules(Passable := Open, Cost := Price);

  const Area: N.Area := N.Reachable(Board, Start, 4, Policy).Unwrap();
  const Route: N.Route := N.FindPath(Board, Start, Goal, Policy).Unwrap();
  Console.WriteLn($"In range {Area.Entries().Length()}");
  for Step: N.Visit in Route.Steps() do
    Console.WriteLn($"{Step.Position.X},{Step.Position.Y} cost {Step.Cost}");
  end for;

  discard T.SetLayer(var Board, T.Cell(X := 1), T.Layer.Terrain(1)).Unwrap();
  if not Route.IsCurrent(Board, Policy) then
    const Next: N.Route := N.FindPath(Board, Start, Goal, Policy).Unwrap();
    Console.WriteLn($"New cost {Next.Cost().Unwrap()}");
  end if;
end;

end program;

```

```text stdout
In range 5
0,0 cost 0
0,1 cost 1
1,1 cost 2
2,1 cost 3
2,0 cost 4
New cost 2
```

The direct route costs eight points. The traveler can spend four.
The route goes around the expensive cell at (1, 0). The range includes the start and all four steps.
Reducing the price of the unused cell changes the best route. Both the old route and the old range become stale.

## Define the movement rules

A `Location` pairs a logical `Position` with the `Tile` at that position.
Construct one `Rules` value for each traveler or group with the same abilities.

| Field | Meaning |
| --- | --- |
| `Passable(Place)` | Return whether the traveler can occupy this cell. Check the terrain and any occupant. The start must also pass this test. |
| `Cost(Origin, Destination)` | Return `Some` with a positive `int32` cost for a legal move. Return `None` to prohibit this direction. The reverse move can have a different cost. |
| `Diagonals` | Select a clearance rule for an eight-neighbor square grid. The default is `Diagonal.BothOpen`. |
| `Revision` | Identify the callbacks and their external inputs. The default is zero. Change this value when the rules or external data change. |
| `MaxCells` | Limit the number of distinct cells read by one query. The default is 65536. The valid range is 1 through 1073741824. |

Keep both callbacks deterministic. They must use the same inputs throughout the search.
The query can skip edges that cannot improve a result. Do not rely on the number or order of callback calls.
Use only the supplied tiles for board data. If a callback consults other cells, include those changes in `Revision`.
If the traveler occupies the start tile, let `Passable` accept that traveler.

### Choose a corner rule

The [logical grid](tilemap.md) supplies the neighbors.
`Topology.Square` has four neighbors. `Topology.Hexagonal` has six.
A hex edge can change both axial coordinates. A corner rule never restricts that edge.

On `Topology.Diagonal`, a move from (x, y) to (u, v) can cross a square corner.
The two side cells are (u, y) and (x, v). The check uses `Passable` and charges only for the destination edge.

| `Diagonal` value | Requirement for a diagonal move |
| --- | --- |
| `Never` | Reject every diagonal. |
| `BothOpen` | Both side cells must be passable. |
| `EitherOpen` | At least one side cell must be passable. |
| `Always` | Ignore side cells. The destination and direction must still permit the move. |

## Read a result

`StepCost(Board, Origin, Destination, Policy)` returns `Ok(Some(Price))` for a legal step.
It returns `Ok(None)` for a blocked or forbidden step or two cells that are not neighbors.
Both positions must be inside the grid. A blocked origin is an error.

`FindPath(Board, Start, Goal, Policy)` returns a `Route`. It has no movement budget.
`Start()` and `Goal()` identify the request, including an unsuccessful search.

| `Route.Status()` | `Steps()` | `Cost()` |
| --- | --- | --- |
| `Status.Found` | The start, each intermediate cell and the goal | `Some` with the total cost |
| `Status.Blocked` | Empty because `Passable` rejects the goal | `None` |
| `Status.Unreachable` | Empty because no legal route connects the two passable cells | `None` |

Each `Visit` contains the cell in `Position` and the cumulative minimum price in `Cost`.
A route from a passable cell to itself has one entry and costs zero.

`Reachable(Board, Start, Budget, Policy)` returns an `Area`.
`Start()` and `Budget()` give the original request. `Entries()` lists each reachable cell once in increasing cost order.
The start costs zero. An exact match with the budget counts.
`Contains(Position)` tests membership. `Cost(Position)` returns `Some` with the minimum cost or `None` outside the range.

To approve a move, first check both results against the live board.
Compare the cost at the goal in the area with the route cost. Both must contain the same price.
For each step after the start, charge only the difference between consecutive cumulative costs.
[Lantern Isles](travel.md) checks each difference with `StepCost`.

## Keep the result current

Both result types keep snapshots of the regions they read. `Regions()` lists each `Dependency` by row and then column.
Each entry contains a signed region `Key` and its `Revision`.
The list includes obstacles, inspected alternatives and side cells that affected the decision.
The final steps alone cannot detect a new shortcut.

1. Give a worker an immutable board, movement rules and the requested endpoints or budget.
2. When it returns, check that the unit, origin, destination or budget still match the active request.
3. Call `IsCurrent(Board, Policy)` on the result, including a blocked or unreachable route.
4. Discard a stale result. Repeat the query on the current board before displaying or executing it.

`IsCurrent` checks the grid, region size, diagonal policy and rule revision.
It rejects missing regions and changed revisions. It also compares the saved regions.
Two edits on different copies of a board can have the same revision and different contents.
An edit elsewhere in a consulted region also invalidates the result.
An edit in an unexamined region leaves it valid. Restoring an identical snapshot can make it valid again.

Release unused results so the runtime can release their region snapshots.
Panning, zooming and changing the [projection](projection.md) preserve logical cells.
Use the [displayed frame](scene2d.md#use-the-displayed-frame) to convert a pointer event to a goal.

## Search order and limits

A* orders candidates by the sum of the known price and `Grid.Distance` to the goal.
For equal sums, it prefers the smaller remaining distance and then the earlier insertion.
It visits neighbors in `Grid.Neighbors` order and keeps the first predecessor at an equal price.

Each legal step costs at least one. Ignoring restrictions and obstacles gives a lower bound on the number of steps.
The grid uses Manhattan distance for four neighbors, Chebyshev distance for eight and axial distance for six.
Removing diagonal edges preserves the lower bound. The estimated remaining cost cannot exceed the cheapest legal route.
The range search uses Dijkstra's algorithm. Its estimate is zero, so equal costs use insertion order.
Both searches accumulate costs in `int64` and ignore superseded queue entries.

Only inspected cells consume the read budget. These include the start, a checked goal, blocked cells and required side cells.
A range query can inspect a neighbor one step outside the movement budget to determine its price.
The query never loads a region or returns a partial answer on failure.

| `NavigationError` | Recovery |
| --- | --- |
| `InvalidBudget` | Supply a nonnegative `int64` movement budget. |
| `InvalidLimit` | Set `MaxCells` within the supported range. |
| `Tile` | Inspect the [tile error](regions.md). Correct an outside position or load the missing region and repeat the query. |
| `BlockedStart` | Select a passable origin or correct the occupancy rule. |
| `InvalidCost` | Return a positive price or `None` for the reported directed edge. |
| `CellLimit` | Increase the read limit or select a smaller search. |

## Sources

[Public API](../../../../src/fpas/std/game/navigation.fpas) ·
[Rules and results](../../../../src/fpas/std/game/navigation/model.fpas) ·
[Tile reads and revisions](../../../../src/fpas/std/game/navigation/access.fpas) ·
[Search](../../../../src/fpas/std/game/navigation/search.fpas) ·
[Tests](testing.md#check-navigation) · [Game sessions](../game.md)
