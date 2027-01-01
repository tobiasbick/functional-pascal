# Switch

Show a setting that takes effect when the user changes it. Pass an ID, a label, the current state and a handler.

![Background sync is on below the email preference.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Switch(
    'sync', 'Background sync', true, function(Enabled: boolean): string;
    begin
      return if Enabled then
        'start-sync'
      else
        'stop-sync'
      end if;
    end function
  );
```

## Interaction

Click the track or activate the focused switch. Use the proposed boolean to start or stop work from the update. Rebuild the view from the accepted state.

## Focus and limits

The switch accepts a scoped focus request. Its animation does not start a job. Keep pending work and error handling in the model.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
