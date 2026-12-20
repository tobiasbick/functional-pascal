# StyledListItem

Show a list row with a time and selection.

![Data display with StyledListItem](../images/data.png)

## Example

[View context](../README.md#example-context) · [Data display](../data.md)

```pascal fragment=gui-view
  const Sample: View := View.StyledListItem(
    'review',
    'Design review',
    D.ItemStyle(Avatar := 'Jonas Berg', Trailing := '45m'),
    'review'
  );
```

## Interaction and focus

Supply an ID, a title, an item style and an activation message. The default style has one line.
Set `Subtitle` for a second line and `Avatar` for initials. Set `Selected` to highlight the row.
Click the row or focus it and press Enter to send the message.

[Source](../../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/datachecks.fpas)
