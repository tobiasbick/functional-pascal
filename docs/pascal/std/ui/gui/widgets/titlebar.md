# TitleBar

Draw a 40-point title row with an optional icon, caption and child controls.
On Windows, set `Gui.Options.CustomTitleBar` to true to replace the system caption.
The default is false. Other platforms keep their system caption.
On a system frame, an explicit TitleBar draws a row without window buttons.

![Windows title bar with a dashboard icon and native window actions](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.TitleBar(
    'caption', [], Nav.TitleBarStyle(Title := 'Dashboard', Icon := Icons.LayoutDashboard)
  );
```

Set `ContentPadding := None` in the [host options](../host.md).
Place the bar above the scrolling content. Keep it visible during redraws.
For a full-height sidebar, place a TitleBar at the top of each column.
Set Border and WindowButtons to false on the sidebar segment. Put the window buttons above the main content.
To use the system caption alone outside Windows, select Empty there.

## Interaction

Drag the title or empty space to move the window. Double-click to maximize or restore it.
CUI handles minimize, maximize, restore and close on the Windows frame.
The close action follows [close interception](../subscriptions.md#confirm-a-close).
Controls in the child array send their own messages.

## Focus and limits

The bar ID scopes its children. For example, target `caption/save` to focus a child named `save`.
Use small controls. CUI clips the application row before the window buttons.
Icon and Title default to empty strings. Border and WindowButtons default to true.
Use up to four segments. Set WindowButtons to false on secondary segments.
Keep one segment with window controls. The terminal has no window frame.

[Navigation options](../navigation.md) · [Renderer test](../../../../../../tests/native/gui/renderer.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
