# Browser host and CUI for web-wasm32

Phase 4 adds a browser host and a software presenter. Phase 5 adds WebGL2.
Both use the [managed runtime](runtime.md#step-1-run-managed-code-without-imports) and one FPAS session per application instance.

## Phase 4. Establish the browser boundary

The [native GUI host](../../pascal/std/ui/gui/host.md#native-window-loop) runs on `Std.Ui.Window` through `Std.Ui.Gui.Host.Session` and uses the core-only CUI library without `cui_app_*`.
Reuse the shared [core and session engine](../../pascal/std/ui/gui/host.md#shared-cui-core-and-session-engine) against the [CUI core](../../../third-party/cui/upstream/cui.h) when porting to the browser.
Keep desktop window creation and `cui_app_*` calls out of the web build.

Use a small probe before porting widgets. Create a context, pass UTF-8 text, invoke one callback and render one software frame.
Test memory growth and destruction in the same probe.

## Build and distribute CUI

Use a separate `cui-wasm32.wasm` module built from the pinned CUI source.
The CUI build can use Clang and `wasm-ld`. Application builds must work with the published SDK alone.
Match the core version, callback signatures, memory layout and feature set across the module and FPAS bindings.
Reject incompatible modules before creating a context.

The upstream web preview links CUI and its C allocator into each application.
Its build provides a reference for rendering and input. A reusable module needs explicit exports and an allocation contract.
Build the software baseline without a SIMD requirement.

Before adding a binary to the SDK, present the source, revision, license, build inputs and purpose for explicit approval.
Include the browser loader and required notices in the proposed distribution.
Verify the package from a directory outside the checkout.

## Share memory and callbacks

Use one ordinary, single-threaded WebAssembly memory and one function table per application.
The CUI module exports both. The FPAS module imports them. Keep one allocator responsible for growing the memory.

1. Instantiate CUI first. Reserve its static data, C stack and allocator metadata.
2. Read the required sizes and alignments from the FPAS module's metadata.
   Reserve ranges for FPAS static data and the shadow stack through the same allocator.
   Pass their bases as immutable imports. Relocate data references before any FPAS initialization code runs.
3. Obtain FPAS heap pages and raw blocks from that allocator. Align each heap page to 64 KiB.
   Return each allocation through the matching release operation.
   Apply the [wasm32 bounds checks](backend.md#linear-memory) to both modules.
4. Reserve a disjoint range of table slots for FPAS callbacks before instantiating the FPAS module.
   Pass the table base as an immutable import. Keep the null slot invalid.
   Check signatures and context lifetime before registering callbacks.
5. Refresh JavaScript views after [memory growth](https://developer.mozilla.org/en-US/docs/WebAssembly/Reference/JavaScript_interface/Memory/grow).
   Interpret pointer bits as unsigned offsets. Copy borrowed buffers before deferring work.
6. On shutdown, stop event delivery and cancel pending callbacks. Destroy the CUI context while its texture callbacks remain valid.
   Release the callback slots and FPAS allocations last. Undo partial initialization in reverse order.

## Match the C ABI

Use the [wasm32 C ABI](https://github.com/WebAssembly/tool-conventions/blob/main/BasicCABI.md) across the semantic checker, [layout calculations](../../../src/fpas/compiler/compiler/image/foreign/layout.fpas) and call generation.
In [Std.Interop.C](../../../src/fpas/std/interop/c.fpas), use 4 bytes for `Long`, `ULong`, `Size` and `PtrDiff`.
Update their conversion checks. Use 4 bytes for C pointers, nullable pointers, callbacks and `uintptr_t` texture handles.
Preserve explicit 64-bit C fields. Audit [GUI bindings](../../../src/fpas/std/ui/gui/host/cui.fpas) for assumed native widths.

Compare sizes, alignment and field offsets with Clang for every CUI record that crosses the boundary.
Include `cui_ctx_desc`, `cui_draw_data`, draw commands and widget options.
Exercise aggregate arguments, aggregate returns and callbacks in both directions. Layout checks alone cannot verify the calling convention.

## Drive a software frame

Let the browser deliver events. Let FPAS own the [MVU session](../../pascal/std/ui/mvu.md#drive-a-session), event order and frame decisions.
Expose separate calls for session startup, event delivery, frame processing and shutdown. Return to the browser after each call.
Keep the sample's model, update and view units identical across desktop and web builds.
Use synchronous updates and host requests. Exclude the task-based [MVU runner](../../pascal/std/ui/mvu/runner.md) until task scheduling is available.
Report an unsupported job or subscription explicitly. Never block the browser while waiting for a worker.

- Route pointer, wheel, keyboard, text composition, focus, resize and scale changes through the `Std.Ui.Window` web adapter.
  Follow the [input router and session rules](../../pascal/std/ui/gui/host.md#shared-cui-core-and-session-engine).
- Schedule one `requestAnimationFrame` for pending redraws. Use `cui_next_wakeup` for the next timer.
  An idle session without deadlines must schedule no work.
- Handle cursor changes, emoji rendering, clipboard requests and IME caret placement through browser services.
  Queue asynchronous results for the next event batch. Never reenter the session from a CUI callback.
  Reject stale asynchronous replies after a focus change or shutdown.
- Render with CUI software into a checked pixel buffer. Convert stride, channel order and alpha for the 2D canvas.
  Publish hit regions only after successful presentation through the [session engine](../../pascal/std/ui/gui/host.md#shared-cui-core-and-session-engine).

## Phase 5. WebGL2 presentation

Consume `cui_get_draw_data` before the next frame invalidates its buffers.
Upload vertices, indices, clip rectangles, R8 atlas regions and RGBA8 textures.
Preserve texture lifetime through the last draw. Handle missing WebGL2 and context loss with the software presenter.
Verify both paths against the same input trace and images.

WebGL2 and [SIMD128](backend.md#phase-5-simd128) can progress independently.
Apply the [browser checks](verification.md#phase-4-browser-and-cui) before the [optimization checks](verification.md#phase-5-webgl2-and-simd128).
