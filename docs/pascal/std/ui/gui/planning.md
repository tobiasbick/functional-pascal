# Planning

Import `Std.Ui.Gui.Planning` as `Plan`. Pass a `Plan.Item` to [View.Planning](widgets/planning.md).
Give each control a stable Id. Indices start at zero. Each activation can also show a Feedback notice.

## Kanban

Pass a Board, a card builder and a BoardAction handler to Kanban.
Give each card a unique integer ID. Supply the IDs in display order in each Column.
Set Width in points and Dot to the heading color. Limit defaults to zero.
A positive limit changes the count and warns when the column exceeds the limit. It does not block a move.

Handle Add with the column index and Open with the card ID. Opened can supply a notice for an ID.
For Moved, remove the card from Source before you insert it at Position in Target.
Apply this order even when both columns are the same.

## WeekCalendar

Set Week.First to the date of the first column. Use Event.Day from 0 to 6.
Use fractional hours for Starts and Ends. For example, 9.5 means 09:30.
Set EndHour above StartHour to override the 07:00 to 21:00 range.
HourHeight defaults to 52 points. The calendar snaps edits to 15 minutes.

## Gantt

Set Schedule.Origin and Days. Each Task starts at Starts and ends before Ends.
Set DependsOn to a predecessor index or −1. Progress ranges from 0 to 1.
With State set to Auto, CUI uses Progress and Today to choose the appearance.
Set Milestone to draw a diamond. DayWidth defaults to 30 points and RowHeight to 40 points.

WeekChange and TaskChange contain Index, Value and Activated.
On a drag, replace the item at Index with Value. On a click, Activated is true.
Set ReadOnly to keep activation and prevent edits. Set Plain to hide the surface and border.

## MonthCalendar

Visible uses the year and month. Selected uses a full date. Zero values start at the current month without a selection.
FirstWeekday counts from Monday at zero. Use Today to override the local date.
Set Hour12 for a twelve-hour clock. CellHeight defaults to 104 points or 44 in compact mode.

MonthEvent.Last is inclusive. Leave it unset for a single day.
Set AllDay for a bar or Hour for a timed entry.
Store Visible and Selected from MonthChange. Index identifies an event or is −1.
Set `Month.Movable` to enable drag and drop on wide month grids.
When `MonthChange.Moved` is nonnegative, use it as the event index. Add `MovedDays` to `First` and to `Last` if present.
Negative offsets move the event earlier. A value of −1 for `Moved` means that no event moved.
Clicked reports a day selection, Activated reports a double-click or Enter, and Changed reports a month change.

[Public types](../../../../../src/fpas/std/ui/gui/planning.fpas) ·
[Message mapping](../../../../../src/fpas/std/ui/gui/mapping/planning.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/planning/native.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/planning/widgets.fpas) ·
[Native checks](../../../../../tests/native/gui/planningchecks.fpas)
