# Scope

Prefix local IDs in a reusable child view. Scope itself draws no pixels. The picture shows a possible grouping of editors.

![Workspace and preferences illustrate independent groups of controls.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Scope(
    'workspace', View.TextInput(
      'name', 'Maya', function(Value: string): string;
      begin
        return Value;
      end function
    )
  );
```

## Interaction

Route child messages as usual. Scope changes identity only. Use MapView to translate child messages into a parent message type.

## Focus and limits

Address the field as `workspace/name` from the host. Use distinct, nonempty scope segments without slashes. Keep the path stable across redraws.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
