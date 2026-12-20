# Link

Activate a text link.

![Disclosure with Link](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Link('owner', '@jonas', 'owner');
```

## Interaction and focus

Give the link a stable Id and visible Text. A click or keyboard activation sends Activate.
The application handles navigation. Place a HoverCard directly after the link for more details.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
