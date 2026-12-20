# ScrollArea

Configure a viewport with ScrollOptions and an array of children. Set an ID to target the region with scroll commands.

![The destination list scrolls above a fixed footer.](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.ScrollArea(
    Layout.ScrollOptions(Id := Some('nav'), Height := Layout.Extent.Fill, Gap := 2.0),
    [View.NavSection('Components'), View.Text('Overview')]
  );
```

## Interaction

Scroll the list with the wheel. An update can send a scroll request to the main area when the destination changes. The region emits no selection message.

## Focus and limits

Child controls own focus. Vertical scrolling is the default. Enable Horizontal for wide content. Give the viewport a bounded height.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
