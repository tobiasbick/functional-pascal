# Tabs

Switch between related views. Supply an ID, labels, selected index, handler and the content for that selection.

![Summary shows the workspace owner beside the Notes tab.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Tabs(
    'tabs', ['Summary', 'Notes'], 0, function(Index: int64): string;
    begin
      return if Index = 0 then
        'summary'
      else
        'notes'
      end if;
    end function, View.Text('Maya Okafor')
  );
```

## Interaction

Select a label with the pointer or CUI keyboard navigation. Store the zero-based index and rebuild the content for that index.

## Focus and limits

CUI manages strip focus. Provide at least one label and a valid index. Only the supplied content is present, so store inactive editor values in the model.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
