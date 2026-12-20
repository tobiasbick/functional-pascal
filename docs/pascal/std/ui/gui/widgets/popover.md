# Popover

Show a panel below a trigger. CUI owns its open state.

![Overlay controls and their anchors](../images/overlays.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Group(
    [
      View.StyledButton(
        'show',
        'Filters',
        Nav.ButtonStyle(Popup := Nav.PopupAction.Toggle('filters')),
        'toggle'
      ),
      View.Popover(
        'filters', 280.0, View.StyledButton(
          'apply', 'Apply',
          Nav.ButtonStyle(Popup := Nav.PopupAction.Close('filters')), 'apply'
        )
      )
    ]
  );
```

## Interaction and focus

Put the popover directly after its trigger in the same scope. Use the same local ID for both popup actions.
Width is in points. Zero uses the CUI default. The child can contain several controls in a Group.

Click the trigger or focus it and press Enter. The example sends `toggle`.
Use Tab to reach Apply. Activating it sends `apply` and closes the panel.
An outside click or Escape dismisses it without sending a button message.
Target the child with `filters/apply`. Edited values remain in the model.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Native adapter](../../../../../../src/fpas/std/ui/gui/buttons/widgets.fpas) ·
[Tests](../../behavior.md#desktop-tests)
