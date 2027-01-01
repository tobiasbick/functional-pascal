# Toc

Navigate a document.

![Reader with Toc](../images/reader.png)

## Example

[View context](../README.md#example-context) · [Reader](../reader.md)

```pascal fragment=gui-view
  const Sample: View := View.Group(
    [
      View.ScrollArea(
        Layout.ScrollOptions(Id := Some('reader'), Height := Layout.Extent.Fixed(120.0)),
        [
          View.TocAnchor('intro'),
          View.Heading('Intro', 3),
          View.Gap(180.0),
          View.TocAnchor('end'),
          View.Heading('Next', 3),
          View.Gap(150.0)
        ]
      ),
      View.Toc(
        'reader',
        [
          Nav.TocItem(Title := 'Intro', Anchor := 'intro'),
          Nav.TocItem(Title := 'Next', Anchor := 'end')
        ],
        0,
        function(Index: int64): string;
        begin
          return if Index = 0 then
            'intro'
          else
            'end'
          end if;
        end function
      )
    ]
  );
```

## Interaction and focus

Click a title or press Tab and Enter to jump to its anchor. Scrolling updates the active title.
Pass the scroll ID, entries, current index and a function that converts the new index to a message.

[Source](../../../../../../src/fpas/std/ui/gui/navigation/reader.fpas)
