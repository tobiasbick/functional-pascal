# Accordion

Expand an answer.

![Data display with Accordion](../images/data.png)

## Example

[View context](../README.md#example-context) · [Data display](../data.md)

```pascal fragment=gui-view
  const Sample: View := View.Accordion(
    'renderer', 'Custom renderer?', false, function(Value: boolean): string;
    begin
      return 'toggle';
    end function, View.Text('Use the draw commands.')
  );
```

## Interaction and focus

Supply a stable ID, a title, the open flag, a boolean handler and the body.
Click the heading or press Tab and Enter. Store the proposed flag separately for each question.
CUI can still request the body while it animates closed.
The host does not set focus by ID on the heading. Use Tab to reach it.

[Source](../../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/datachecks.fpas)
