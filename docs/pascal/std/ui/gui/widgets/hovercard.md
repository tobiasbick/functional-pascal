# HoverCard

Inspect the previous control.

![Disclosure with HoverCard](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Group(
    [
      View.Link('owner', '@jonas', 'owner'),
      View.HoverCard('details', X.Hover(Width := 300.0), View.Text('Rendering team'))
    ]
  );
```

## Interaction and focus

Place the card immediately after its anchor. Give the card its own Id.
Rest the pointer on the anchor for Delay seconds. Zero uses 0.45 seconds.
Width sets the card width in points. Placement selects the popup edge.
The card can contain interactive children. Keep essential information accessible without hover.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
