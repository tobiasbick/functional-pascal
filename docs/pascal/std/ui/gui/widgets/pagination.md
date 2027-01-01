# Pagination

Choose a page. Supply an ID, the current page index, the page count and a handler.

![Navigation page with Pagination](../images/navigation-page.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Pagination(
    'pages', 0, 12,
    function(Value: int64): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Supply a positive int32 page count and a valid zero-based index. The displayed numbers start at one.
Click a page or an arrow. Use Tab and Enter to activate a focused button.
CUI disables the arrows at the limits and reduces the number of buttons in narrow rows.
The handler receives the proposed zero-based index as an `int64`.

[Source](../../../../../../src/fpas/std/ui/gui/navigation/paths.fpas) ·
[Native tests](../../../../../../tests/native/gui/inputchecks.fpas)
