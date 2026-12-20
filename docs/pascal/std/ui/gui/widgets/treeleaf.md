# TreeLeaf

Choose a file in a tree.

![Data display with TreeLeaf](../images/data.png)

## Example

[View context](../README.md#example-context) · [Data display](../data.md)

```pascal fragment=gui-view
  const Sample: View := View.TreeLeaf('slider', 'slider.c', '', true, Some('select'));
```

## Interaction and focus

Supply an ID, a title, an icon, a selection flag and an optional message.
An empty icon uses the CUI file glyph. Click or focus the leaf and press Enter to send the message.
Use `None` for a file with no action. The model supplies the selected state.

[Source](../../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/datachecks.fpas)
