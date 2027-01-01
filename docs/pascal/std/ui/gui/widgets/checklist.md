# Checklist

Complete onboarding steps.

![Disclosure with Checklist](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Checklist(
    'setup',
    [X.Step(Title := 'Choose a name', Action := 'Choose')],
    X.ListStyle(),
    function(Edit: X.StepEvent): string;
    begin
      return 'step';
    end function,
    true
  );
```

## Interaction and focus

Supply a nonempty array of steps. Each step has Title, Description, Action and Done.
The default heading is Get started. Set Title and Description on ListStyle to change the header.
Activate a circle to send Toggle with a zero-based index and the new value.
The first incomplete step can show a button. It sends Action with its index.
Commit completion in the model. Celebrate shows a success toast for the action.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
