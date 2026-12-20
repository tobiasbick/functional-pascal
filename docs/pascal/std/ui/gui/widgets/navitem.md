# NavItem

Represent one destination. Pass its ID, caption, icon, highlight group, selection flag and activation message.

![Overview is selected under Components.](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.NavItem(
    'overview',
    'Overview',
    Icons.LayoutDashboard,
    'pages',
    true,
    'show-overview'
  );
```

## Interaction

Activate the item to send `show-overview`. Update the selected destination and content together. Use the same highlight name for sibling destinations.

## Focus and limits

Request focus with the item ID. Selection and keyboard focus are independent. Shared highlight animation requires a common container.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
