# Dropzone

Accept files.

![Capture with Dropzone](../images/capture.png)

## Example

[View context](../README.md#example-context) · [Capture](../capture.md)

```pascal fragment=gui-view
  const Sample: View := View.Dropzone(
    'files', Cap.Drop(Accept := 'png;pdf'), function(E: Cap.Event): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Drop files to send accepted paths. Click to request a file dialog.
Separate extensions in Accept with semicolons. Leave Accept empty to accept all files.
Set Compact for a single row. Title, Description and Icon replace the defaults.

[Source](../../../../../../src/fpas/std/ui/gui/capture/widgets.fpas)
