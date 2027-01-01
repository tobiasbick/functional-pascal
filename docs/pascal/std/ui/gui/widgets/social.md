# Social

Show conversations and media.

![Social and media](../images/social.png)

## Example

[View context](../README.md#example-context) · [Items, settings and defaults](../social.md)

```pascal fragment=gui-view
  const Sample: View := View.Social(
    Social.Item.Comment(
      Social.Post(Id := 'review', Author := 'Maya', Body := 'Ready for review.'),
      function(Value: Social.Reaction): string;
      begin
        return if Value.Reply then
          'reply'
        elsif Value.Liked then
          'liked'
        else
          'removed'
        end if;
      end function
    )
  );
```

## Interaction and focus

Pass a Social.Item as Content. Use Tab to move between focusable controls.
Click a comment heart or Reply to receive a Social.Reaction.
Hover over the avatars to see names. Hover over the ticker to pause it.
Chat bubbles, dividers, typing dots and counters display information.

Drag the carousel or use the arrows and dots to select a slide.
Use Left and Right on a focused carousel, comparison divider or card stack.
The controls report a slide index, divider position or flick direction.

Use the wheel to zoom around the pointer. Drag to pan. Double-click to switch zoom.
With viewer focus, use the arrows to pan, = and − to zoom, 0 to fit and 1 for actual size.
Drag crop handles to resize. Drag inside the crop or use the arrows to move it.
Hold Shift for ten-pixel steps. Store the camera and crop messages in your model.

[Source](../../../../../../src/fpas/std/ui/gui/social/widgets.fpas)
