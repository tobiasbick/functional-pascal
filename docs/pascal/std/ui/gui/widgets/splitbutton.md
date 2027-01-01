# SplitButton

Choose a primary or related command.

![Actions with SplitButton](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.SplitButton(
    'save',
    'Save',
    Icons.Save,
    Nav.ButtonVariant.Default,
    [A.Item(Label := 'Save as draft', Icon := Icons.FileText)],
    function(Index: int64): string;
    begin
      return 'selected';
    end function
  );
```

## Interaction and focus

Give the button an ID, caption, icon, variant and at least one labeled item.
The default variant is primary. Leave an icon empty to omit it.
Click the main button or focus it and press Enter to send zero.
Open the arrow with a click or Down. Select a command to send its one-based index. Escape closes the menu.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
