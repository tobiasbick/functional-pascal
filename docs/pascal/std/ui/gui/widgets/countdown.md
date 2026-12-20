# Countdown

Count down from a duration.

![Disclosure with Countdown](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Countdown('launch', 20538.0, X.Clock(Compact := true));
```

## Interaction and focus

Seconds sets the duration from the first frame for Id. Use a new Id to restart.
The clock uses CUI time and stops at zero. Compact uses small digits and colons.
HideDays adds whole days to the hour count. The clock takes no focus or input.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
