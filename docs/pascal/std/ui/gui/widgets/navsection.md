# NavSection

Label the next group of navigation items. The title is the only argument.

![Components introduces the first group of destinations.](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.NavSection('Components');
```

## Interaction

Place the heading before the first item in the group. It has no click handler or selection message. Use NavItem for each destination.

## Focus and limits

The heading has no focus ID. In a scrolling sidebar it moves with the list. Keep interactive commands out of the caption.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
