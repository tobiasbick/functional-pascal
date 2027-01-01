# Veil

Reveal covered content.

![Disclosure with Veil](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Veil(
    'ending', false, X.Veil(Toggle := true), function(Shown: boolean): string;
    begin
      return if Shown then
        'show'
      else
        'hide'
      end if;
    end function, View.Text('The ending')
  );
```

## Interaction and focus

Shown controls visibility. Click or activate the cover with the keyboard to request a change.
Set Toggle to let another click cover the content again. Commit the Boolean from Set.
Use Label, Hint, Radius, Width and Color for presentation. The default surface is muted.
The child still renders under the cover. Never use a veil to protect confidential data.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
