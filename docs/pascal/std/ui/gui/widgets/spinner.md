# Spinner

Indicate work in progress.

![Feedback page with Spinner](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.Spinner(40.0, F.SpinnerStyle.Orbit, Layout.Color.Default);
```

## Interaction and focus

Choose `Arc` for a rotating arc or a dot pattern such as `Orbit`. Zero points selects the native size.
Use `Layout.Color.Default` for the theme color.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
