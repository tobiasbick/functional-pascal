# TocAnchor

Mark a heading.

![Reader with TocAnchor](../images/reader.png)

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

Put each marker directly before its heading inside the scroll area. Give it a unique ID.
The marker takes no keyboard focus. Use its ID in the corresponding contents entry.

[Source](../../../../../../src/fpas/std/ui/gui/navigation/reader.fpas)
