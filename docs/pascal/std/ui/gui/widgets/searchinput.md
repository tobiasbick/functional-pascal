# SearchInput

Use the search editor for a one-line filter. Its parameters are the ID, current query and change handler.

![Search projects contains Release notes and a clear control.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.SearchInput(
    'query', 'Release notes', function(Query: string): string;
    begin
      return Query;
    end function
  );
```

## Interaction

Focus the field and type a query, clear it with the pointer or press Enter. Recompute results from the string in the update.

## Focus and limits

Target the editor ID for focus. Edits and submission share the callback. Filtering and matching rules belong to the application.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
