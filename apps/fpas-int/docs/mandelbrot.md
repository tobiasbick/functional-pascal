# Fractal explorer

## Windows and controls

Use **New Fractal** to add a tab. Select the tab or drag it to an edge to split the workspace.
**Reset layout** brings the windows back into one tab strip. Closing a tab discards its settings.

Each window has its own toolbar. The arrow icon pans the image by dragging.
The magnifier selects a rectangle in either direction. Release to recompute the smallest
view that contains the selection and preserves the image aspect ratio.
The wheel zooms around the pointer in both modes. The renderer recomputes the pixels.
The circular arrow restores the defaults of the active fractal family.
The sliders show or hide the attached properties.

**Center X** and **Center Y** set the real and imaginary coordinates between −3 and 3.
**Zoom** ranges from 0.5× to 4096×. At 1× the image spans 3.6 units horizontally.
Choose **Fractal** to switch between Mandelbrot, Julia, Burning Ship, Tricorn and Newton.
For Julia, adjust **Julia X** and **Julia Y** between −2 and 2.
**Width (px)** and **Height (px)** set the source resolution from 1 to 2048 pixels per axis.
**Iterations** ranges from 8 to 2048.
Double-click a number, type the value and press Enter. Larger images take longer to compute.
The default is 320 × 200. Resizing the window only changes the display scale.
Scroll down to try Seahorse Valley or Elephant Valley in Mandelbrot at the current resolution.

## Rendering

Each pixel samples the center of a square in the complex plane.
The [renderer](../src/fractal/mandelbrot/render.fpas) supports five families:

- **Mandelbrot**: starts at zero and repeats `z = z² + c` (skips the main cardioid and period-2 bulb).
- **Julia**: starts at the pixel coordinate and repeats `z = z² + c` with constant `c = (Julia X, Julia Y)`.
- **Burning Ship**: repeats `z = (|Re(z)| + i|Im(z)|)² + c`.
- **Tricorn**: repeats `z = conj(z)² + c`.
- **Newton**: applies `z → (2z + 1/z²) / 3` for the basins of `z³ − 1` with fixed root colors.

Escape-time families stop when the magnitude exceeds two or the iteration count reaches the limit.
Dark pixels indicate that the orbit did not escape within that limit.
Smooth coloring uses two more steps after escape to interpolate between palette colors.
Turn **Smooth** off to see discrete bands. Choose Aurora, Lagoon or Ember under **Palette**.
Newton ignores **Palette** and shades each root basin by iteration count when **Smooth** is on.

## Model, view and update

The [window model](../src/fractal/state.fpas) routes messages by dock slot.
The [window view](../src/fractal/window.fpas) maps each document to its own widget scope
and starts a render subscription for each open document with pending changes.
Closing a tab releases its frame and invalidates pending render replies.

Each tab has a separate [model](../src/fractal/mandelbrot/state.fpas).
Its [view](../src/fractal/mandelbrot/view.fpas) builds the toolbar, inspector and image canvas.
The [update function](../src/fractal/mandelbrot/update.fpas) advances the revision when the render parameters change.
The renderer computes interleaved rows in parallel. The view keeps the last frame until the matching revision arrives.

[Tests](../tests/mandelbrot.fpas) · [Run the app](../README.md)
