# VirtualList

Build only the rows near the viewport.

![Data display with VirtualList](../images/data.png)

## Example

[View context](../README.md#example-context) · [Data display](../data.md)

```pascal fragment=gui-view
  const Sample: View := View.VirtualList(
    'invoices', 10000, 36.0, Layout.Extent.Fixed(220.0), function(Index: int64): View;
    begin
      return View.Container(
        Layout.BoxOptions(Height := Layout.Extent.Fixed(36.0)),
        [View.Text('Invoice')]
      );
    end function
  );
```

## Interaction and focus

Supply an ID, a nonnegative row count, a positive row height, a viewport height and a row function.
CUI asks for zero-based indices in the visible range and a small buffer on both sides.
Give each row the specified height. Keep the builder free of side effects.
Scroll with the wheel. The list sends no message. Interactive rows can receive focus and send messages.

[Source](../../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/datachecks.fpas)
