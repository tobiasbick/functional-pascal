# Text and display

Select **Text and display** or run the gallery with `display`.

- Compare a heading, body text, a label, secondary text and muted text. The command uses inline code.
- The next row pairs a file icon with a caption. The emoji counts and shortcut are examples.
- The image uses the same [landscape](../src/shared/landscape.fpas) as Disclosure.
- Click a color in **Interactive canvas**. The ring marks the selected color.
  The selection survives page changes and stays independent of the sidebar accent.

The [Linux pixel test](../tests/pixels.fpas) compares the page with a reviewed native frame at 1240 × 1080.
Use the software renderer at scale 1 with Noto Color Emoji. Other system emoji fonts can produce different pixels.
The gallery uses 22 points for emoji. At 18 points, CUI can omit large bitmap glyphs when scaling them down.
The original CUI gallery has no combined page for these examples.

![Text presets, icon, reactions, shortcut, image and swatches](images/display.png)

[View](../src/pages/typography/view.fpas) · [State](../src/pages/typography/state.fpas) · [Update](../src/pages/typography/update.fpas) · [Tests](../tests/pageupdates.fpas) · [Gallery](../README.md#gallery-navigation)
