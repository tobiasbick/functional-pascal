# WebAssembly gaps

Remove each item when its checks pass. Keep test instructions in the [compiler documentation](../pascal/program-structure/compiler/web.md#test-the-browser-host).

## Memory streams

- [Memory streams](../pascal/std/io/streams/memory.md) use shared atomic positions and mailbox storage.
  WASI rejects those native operations with `FP3095`. Check range reads, bounded writes and shared state
  when these operations become available. Buffered standard handles already work on WASI.

## Dictionary lookup

- Implement `Op.DictTryGet` for WebAssembly. A `wasi-wasm32` Release build that calls
  [Dictionaries.TryGet](../pascal/std/collections/dictionaries.md) reports `FP3301` for operation 79.
  Check present and absent keys and a stored `None`. Then use the single lookup in
  [Memo.GetOrCompute](../pascal/std/functional/memo.md) and run its example on both native hosts and WASI.

## Widgets and grid editors

- Compare [specialized controls](../pascal/program-structure/compiler/web-widgets.md#operate-specialized-controls) with the desktop for actions that lack paired assertions.
  Compare ordered messages, focus and model changes after keyboard input, pointer gestures, cancellation and disabled input.
- Check [grid editors](../pascal/program-structure/compiler/web-widgets.md#edit-grid-cells) during sorting, resizing and virtual scrolling.
  Combine Tab, Escape, commit and delayed paste with a change of row identity.
  Check partly clipped cells against the desktop. Reject stale actions on hidden or recycled cells.
- Extend [image comparisons](../pascal/program-structure/compiler/web-widgets.md#reproduce-a-native-reference) to edited cells, overlays, scrolled lists, drag results and intermediate animation frames.
  Fix the clock, viewport and fonts. Compare software pixels exactly at 1x and 2x.
  For WebGL2, allow at most 16 levels per channel and a mean absolute difference of 0.01 across all channels.

## Screen readers and braille

- Repeat the [assistive technology checks](../pascal/program-structure/compiler/web-assistive.md#check-the-results) with another screen reader, such as NVDA on Windows.
  Check focus order, roles, values and file results. Keep cancelled drafts, passwords and verification codes private.
- Check cursor movement, panning and displayed values on a physical braille display.
- Have a listener assess speech intelligibility during navigation, editing and file selection.

## File access

- Repeat the [system picker checks](../pascal/std/ui/gui/browser-files.md) outside the WSL test desktop.
  Cover nested folders, equal file names, cancellation, denied access and the 4 MiB transfer boundary.
  Replace the selection during a read and close the session during a request. Reject stale results.
- Compare exported bytes after a confirmed save and after a download on each additional host.
  Keep [save and download results](../pascal/std/ui/gui/browser-files.md#handle-the-result) distinct. A denied save must never start a download.

## GUI gallery

- Run the [gallery browser test](../../apps/gui-gallery/docs/verification.md#browser) across all 34 destinations in Edge.
  Check scrolling to Files in Firefox and on physical touch devices.
  Distinguish a tap, a vertical swipe and a drag after a hold. Check for duplicate activation.
- Compare more gallery states with the desktop. Start with grid commit and cancellation, the open drawer, an overlay and a scrolled page.
  Check model state and focus separately from the rendered image.
- Measure cold startup and page changes with the release site at several display scales.
  Record transferred bytes, time to the first usable frame and peak linear memory.

## Performance and hardware

- Run the [renderer tests](../pascal/program-structure/compiler/web.md#test-the-browser-host) on physical Linux graphics and on a discrete GPU.
  Record the active adapter and driver. Complete the Windows Firefox input trace with document focus.
- Compare software and WebGL2 during scrolling, text and texture updates, resize and context loss.
  Measure presentation separately from pixel readback. Verify one dispatch per action after fallback.
- Measure [worker](../pascal/program-structure/compiler/web.md#run-background-jobs) input latency under sustained CPU load.
  Include short-lived workers in the simultaneous memory peak, even if they exit before their first reply.
- Measure the effect of [SIMD128 vector locals](../pascal/program-structure/compiler/wasm.md#simd128) with otherwise identical compiler builds.
  Compare both builds with scalar code for short inputs, all 16 start offsets and scalar tails.
  Record module sizes and timing variation.

Use the same workload and warm-up for each comparison. Report the median and 95th percentile over at least five runs.

## Portable math

Implement the missing [math functions](../pascal/std/math.md#input-and-result-rules) without native libraries or browser imports.

- `BinaryExponent`, `ScaleByPowerOfTwo` and `NextAfter`. Check the dependent routines `Decompose` and `Ulp`.
- `Modulo`, `Remainder` and `RoundAwayFromZero`.
- `FusedMultiplyAdd` with a single rounding.
- `Cbrt`, `Pow`, `Hypot`, `Exp`, `Exp2`, `Expm1`, `Log`, `Log2`, `Log10` and `Log1p`.
- `Sin`, `Cos`, `Tan`, `Asin`, `Acos`, `Atan` and `Atan2`.
- `Sinh`, `Cosh`, `Tanh`, `Asinh`, `Acosh` and `Atanh`.
- `Erf`, `Erfc`, `Gamma` and `LogGamma`.

Verify each group against the [real-number cases](../../tests/fpas/std/math/real.fpas) on freestanding, WASI and web targets.
Check signed zero, subnormal results, rounding, diagnostics and imports.
Compare the [gallery chart samples](../../apps/gui-gallery/src/shared/curves.fpas) before replacing the local approximations.
