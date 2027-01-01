# ExpandableCard

Expand a card.

![Disclosure with ExpandableCard](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.ExpandableCard(
    'Billing', true, X.Card(Badge := 'Active'), function(Open: boolean): string;
    begin
      return if Open then
        'open'
      else
        'close'
      end if;
    end function, View.Text('7 of 10 seats')
  );
```

## Interaction and focus

Title identifies the card. Use a scope for repeated titles.
Open controls the body. Activate the header to send the proposed Boolean to Change.
Commit it in the model. Description, Icon and Badge are optional. BadgeTone defaults to neutral.
CUI can still draw the body during the closing animation.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
