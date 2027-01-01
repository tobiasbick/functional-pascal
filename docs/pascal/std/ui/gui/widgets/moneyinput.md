# MoneyInput

Edit a currency amount.

![Smart inputs with MoneyInput](../images/smart.png)

## Example

[View context](../README.md#example-context) · [Inputs](../inputs.md)

```pascal fragment=gui-view
  const Sample: View := View.MoneyInput(
    'amount', 1249.5, Inputs.MoneyStyle(Code := 'USD'), function(Value: float64): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Click the field or press Tab to focus it. Enter digits and a decimal separator.
The control sends numeric changes as you type. It groups digits when focus leaves.
Symbol defaults to the dollar sign. Code follows the number.
Set Decimals to zero for two decimal places, −1 for whole units or 1 to 61 for a fixed precision.
Use Label and Hint to explain the amount.

[Source](../../../../../../src/fpas/std/ui/gui/inputs/smart.fpas)
