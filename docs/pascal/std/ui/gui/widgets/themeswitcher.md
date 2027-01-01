# ThemeSwitcher

Select light, dark or system mode.

![Actions with ThemeSwitcher](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.ThemeSwitcher(
    'theme', 0, function(Value: int32): string;
    begin
      return 'theme';
    end function
  );
```

## Interaction and focus

Supply an ID and a mode. Use zero for light, one for dark or two for system.
Use -1 to initialize from the current CUI theme. Click a segment or use the arrow keys with focus.
Store the returned mode. CUI applies light and dark. The host chooses how to handle system mode.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
