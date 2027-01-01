# Segmented

Select one item from a short list. Pass the ID, segments, selected index, size, full-width flag and handler.

![Light and Dark occupy a single segmented control.](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Segmented(
    'theme',
    [Nav.Segment(Caption := 'Light'), Nav.Segment(Caption := 'Dark')],
    0,
    Nav.Size.Medium,
    true,
    function(Index: int64): string;
    begin
      return if Index = 0 then
        'light'
      else
        'dark'
      end if;
    end function
  );
```

## Interaction

Choose a segment and store its zero-based index. Update Appearance for a theme selector. Each segment can include an icon.

## Focus and limits

Focus targets the control ID. Use a nonempty list and an index within it. Full width uses the available row width.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
