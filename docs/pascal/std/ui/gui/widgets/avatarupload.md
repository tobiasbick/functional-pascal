# AvatarUpload

Replace a profile photo.

![Capture with AvatarUpload](../images/capture.png)

## Example

[View context](../README.md#example-context) · [Capture](../capture.md)

```pascal fragment=gui-view
  const Sample: View := View.AvatarUpload(
    'avatar', Cap.Photo(Name := 'Maya Okafor', Size := 88.0), function(E: Cap.Event): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Drop an image to replace the initials or the previous photo. Click to request a file dialog.
Name supplies the initials. Size sets the diameter in points. Zero selects 88 points.

[Source](../../../../../../src/fpas/std/ui/gui/capture/widgets.fpas)
