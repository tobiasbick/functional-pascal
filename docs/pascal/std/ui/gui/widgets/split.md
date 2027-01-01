# Split

Divide the available area between two child arrays. Supply an ID, options, initial fraction, ratio handler and both arrays.

![A draggable divider separates the workspace from preferences.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Split(
    'panes', Layout.SplitOptions(MinFirst := 200.0), 0.5, function(Ratio: float32): string;
    begin
      return if Ratio < 0.5 then
        'narrow'
      else
        'wide'
      end if;
    end function, [View.Text('Workspace')], [View.Text('Preferences')]
  );
```

## Interaction

Drag the divider. The example classifies the proposed fraction. In a resizable editor, return the fraction in a typed message and store it for the next frame.

## Focus and limits

Use child IDs for focus. Keep the ratio between zero and one. Vertical puts the first pane above the second. Zero minimums use native defaults.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
