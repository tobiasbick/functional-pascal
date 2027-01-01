# Image

Display raw RGBA pixels or an encoded image.

![Disclosure with Image](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Image(
    'red', function(): X.Pixels;
    begin
      return X.Pixels(Width := 1, Height := 1, Data := [255, 0, 0, 255]);
    end function, X.Picture(Width := Layout.Extent.Fixed(32.0), Height := Layout.Extent.Fixed(32.0))
  );
```

## Interaction and focus

Supply `Width` and `Height` in pixels. By default, `Data` holds four RGBA bytes per pixel in row order.
For a PNG or JPEG in memory, return `X.Pixels(Width := W, Height := H, Data := Bytes, Encoded := true)`.
CUI decodes the bytes when it creates the texture. Rendering fails if decoding fails
or the decoded dimensions differ from the supplied dimensions.
The renderer caches the image by scoped Id for the window lifetime.
Use a new Id for different pixels. Picture controls display Width, Height, Radius and Tint.
The image takes no focus. Place it in a Veil for a reveal action.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/images.fpas)
