# Row

Place children from left to right with Flow. Gap counts empty cells between children.

![Queue actions share a row.](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=tui-view
  const Sample: View := View.Row(
    [
      View.Button('primary', 'Primary', 'save', true),
      View.Button('secondary', 'Secondary', 'cancel', true)
    ],
    Views.Flow(Gap := 1)
  );
```

## Interaction

Tab visits enabled visible actions in layout order. Each action sends its own message. The row does not wrap automatically.

## Focus and limits

The host skips fully clipped actions. Stack controls vertically when their captions cannot fit. Align controls the vertical placement.

[Terminal layout](../layout.md) · [Frame tests](../../../../../../tests/fpas/std/ui/tui/frames.fpas)
