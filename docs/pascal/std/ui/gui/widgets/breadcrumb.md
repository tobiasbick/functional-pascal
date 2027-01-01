# Breadcrumb

Show a path. Supply the labels, a feedback flag and a handler.

![Navigation page with Breadcrumb](../images/navigation-page.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Breadcrumb(
    ['Home', 'Projects', 'Settings'], true,
    function(Value: int64): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Supply at least one label. The last label is the current destination and cannot receive focus.
Click an ancestor or use Tab and Enter. Set feedback to true to show its caption in a toast.
CUI uses ancestor labels as IDs. Use distinct labels and scope repeated paths.
The handler receives the proposed zero-based index as an `int64`.

[Source](../../../../../../src/fpas/std/ui/gui/navigation/paths.fpas) ·
[Native tests](../../../../../../tests/native/gui/inputchecks.fpas)
