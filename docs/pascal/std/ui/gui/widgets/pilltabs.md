# PillTabs

Choose a tab with an optional glyph. Supply an ID, a list of segments, the selected index and a handler.

![Navigation page with PillTabs](../images/navigation-page.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.PillTabs(
    'tabs', [Nav.Segment(Caption := 'Account'), Nav.Segment(Caption := 'Billing')], 0,
    function(Value: int64): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Use Tab to focus the strip. Click a tab or use the arrow keys to select another tab.
Supply at least one segment and a valid zero-based index. Each segment has a caption and an optional icon.
CUI uses the natural width. Place the active content in a separate view.
The handler receives the proposed zero-based index as an `int64`.

[Source](../../../../../../src/fpas/std/ui/gui/navigation/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/inputchecks.fpas)
