# ExpandableText

Expand a text excerpt.

![Disclosure with ExpandableText](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.ExpandableText(
    'intro',
    'Introduction to the project',
    X.Excerpt(Lines := 2),
    'toggle'
  );
```

## Interaction and focus

CUI keeps the expansion state under Id. Lines sets the collapsed line count. Zero uses three lines.
Size sets the font size. Color and FadeTo select the text and surface colors.
When the text overflows, activate Show more or Show less to send Toggle.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
