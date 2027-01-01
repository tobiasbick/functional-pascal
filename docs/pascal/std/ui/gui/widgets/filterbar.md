# FilterBar

Collect search text and filters.

![Data grid with FilterBar](../images/datagrid.png)

## Example

[View context](../README.md#example-context) · [Data grid](../grid.md)

```pascal fragment=gui-view
  const Sample: View := View.FilterBar(
    G.Bar(
      Id := 'filters',
      Fields := [G.Field(Name := 'Team', Values := ['Engine', 'Docs'])],
      Value := G.Filters(Masks := [1])
    ),
    function(Value: G.Filters): string;
    begin
      return Value.Search;
    end function
  );
```

## Interaction and focus

Pass a stable ID and one through 32 fields. Each field lists one through 32 values.
Set one 32-bit mask per field. Bit zero selects the first option. Set unused bits to zero.
Use an empty icon for a text label. Search has 64 UTF-8 bytes including the terminator.
Set Capacity to zero to hide search. Focus search to type. Click a chip to change its values.
Tab moves between controls. Clear all removes the filters. Change receives the new `G.Filters`.

[Source](../../../../../../src/fpas/std/ui/gui/grid/widgets.fpas)
