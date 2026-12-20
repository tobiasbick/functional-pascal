# Social and media

Import `Std.Ui.Gui.Social` as `Social`. Pass a `Social.Item` to [View.Social](widgets/social.md).
Its type parameters are the message type and the child view type.
Use stable local IDs. Keep all strings free of null characters.

## Chat and comments

Use ChatDivider for a group label and TypingIndicator for a name.
ChatMessage takes a Bubble. Set Mine for outgoing messages and Grouped for continuation lines.
Last shows the incoming avatar or the outgoing status. Time and Author supply the labels.
Markdown enables compact formatting. The view does not report Markdown link or task actions.

Comment takes a Post with Author, Body, Time, Badge and Edited.
Each level of Depth indents a reply by 44 points.
The heart toggles Liked and changes Likes. A liked comment needs at least one like.
Keep Likes between zero and 2,147,483,646. Reply sets the Reply flag in the reaction message.
Supply the updated counts on the next frame.

Presence takes a nonempty array of Person values. Idle dims the avatar and adds an away label.
The default size is 30 points. CUI shows five avatars by default and counts the others.
Hover to spread the avatars and read their names.

## Figures and cards

Counter rolls to a new numeric value. NumberStyle uses whole numbers and a 32-point display font by default.
Use GroupThousands to insert commas. The literal Prefix cannot contain a percent sign.
Ticker takes a nonempty array of Figure values. Delta gives the percent change.
LowerIsBetter marks decreases as good. The strip defaults to 40 points high and 40 points per second.
It pauses under the pointer.

Carousel takes a Tour, a nonempty array of slides and a callback for the zero-based index.
The default height is 220 points. The default gap is 12 points. Advance sets the delay in seconds.
Zero disables automatic movement. Hover pauses the timer. Loop wraps at the ends.
NoDots and NoArrows hide the two navigation controls. CUI shows dots for up to 64 slides.

CardStack takes a Deck and a nonempty array of cards. The first card is on top.
The default stack shows three cards at a height of 320 points.
A flick sends −1 for left or 1 for right. Set Left and Right for optional notifications.
Update the array to remove the top card. Use distinct child IDs within each scope.

## Image tools

Give each Image a stable ID, pixel dimensions and a loader for [RGBA rows or encoded bytes](widgets/image.md).
The host loads a texture once per scoped ID and `Revision` (default zero).
Change `Revision` when the pixels or dimensions change. The host replaces a resized texture.
Use consistent dimensions and one revision per scoped ID in each frame.
The loader must return the declared dimensions and four bytes per pixel.

`ImageCanvas(Id, Picture, Start, SelectArea, Change)` fits the image into the available space.
The callback receives `Gesture.Press(At)`, `Gesture.Release(At)` or `Gesture.Wheel(At, Lines)`.
Coordinates run from (0, 0) at the top left to (1, 1) at the bottom right of the image.
Press and wheel ignore the margins. Release can fall outside the image. Positive lines scroll up.
Store the press point in `Start` to preview a rectangle when `SelectArea` is true or a pan otherwise.
Clear it on release. The application decides how to transform the image.

ImageViewer takes a Viewer. Store the Camera from each change.
Zoom is the number of screen points per image pixel. Zero fits the image.
The maximum zoom defaults to 16. NoToolbar hides zoom controls. Checkerboard shows transparency.

Cropper takes a Crop. Store the returned Region in image pixels.
An empty region initializes a centered selection. Aspect locks the width to height ratio.
Zero allows free sizing. RoundMask forces a square. The minimum edge defaults to 16 pixels.

Both tools default to the available width and 360 points high.
ImageCompare takes a Comparison. Position ranges from zero to one and defaults to 0.5.
Set Aspect to crop the images to fill the area. Height defaults to 280 points.
BeforeLabel and AfterLabel replace the two default captions.

[Public types](../../../../../src/fpas/std/ui/gui/social.fpas) ·
[Message mapping](../../../../../src/fpas/std/ui/gui/mapping/social.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/social/native.fpas) ·
[Image canvas](../../../../../src/fpas/std/ui/gui/social/surface.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/social/widgets.fpas) ·
[Native checks](../../../../../tests/native/gui/socialchecks.fpas)
