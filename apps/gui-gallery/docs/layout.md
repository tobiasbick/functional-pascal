# Layout

Select **Layout** in the sidebar or start the gallery with `layout-page`.

- **Layered stack** places the **On top** badge over a skeleton in one container.
- **Reading direction** mirrors the buttons and the larger start padding in the second row.
  The buttons demonstrate placement. They do not change the page.
- **Horizontal scrolling** shows six cards. Scroll sideways or hold Shift and use the mouse wheel.
  A faded edge indicates more cards in that direction.

The [Linux regression test](../tests/pixels.fpas) uses the reviewed native frame below at 1240 × 960 and scale 1.
The [test driver](../tests/reference/fixed.fpas) renders the gallery view at 18 ms.
The skeleton shimmer then has the same position as in the reviewed image, regardless of window startup time.
The original CUI gallery has no combined page for these examples.

![Layered badge, mirrored rows and scrollable cards](images/layout-page.png)

[View](../src/pages/layout/view.fpas) · [Gallery and responsive grid](../README.md#layout-scenes)
