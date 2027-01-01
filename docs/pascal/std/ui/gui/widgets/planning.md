# Planning

Plan work and events.

![Planning](../images/planning.png)

## Example

[View context](../README.md#example-context) · [Items, settings and defaults](../planning.md)

```pascal fragment=gui-view
  const Sample: View := View.Planning(
    Plan.Item.MonthCalendar(
      Plan.Month(Id := 'month', Events := []),
      function(Value: Plan.MonthChange): string;
      begin
        return if Value.Activated then
          'open'
        else
          'select'
        end if;
      end function
    )
  );
```

## Interaction and focus

Drag a Kanban card to another position or column. Click + to request a card.
Drag a week event or its bottom edge to move or resize it.
Drag a Gantt bar or either end to change its dates.
With month focus, use the arrows to select a day and Page Up or Page Down to change months.
Press Home for today and Enter to activate the selection.
Set `Movable := true` to drag an event on a wide grid. Apply the signed `MovedDays` offset to the event at `Moved` when that index is nonnegative.

[Source](../../../../../../src/fpas/std/ui/gui/planning/widgets.fpas)
