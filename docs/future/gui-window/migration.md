# Switch the SDK to FPAS windows

## Record the reference results

In [phase 0](contract.md), record the SDK revision, CUI snapshot, backend, renderer, display scale and driver for each run.
Use native Windows tools on Windows. Use Linux tools and a Linux filesystem for Linux builds.
Keep local logs and comparison images in `.temp-data/`.

| Check | Evidence to keep |
| --- | --- |
| [Native window tests](../../pascal/std/ui/window/testing.md) | Input order, wake delivery, close handling and display transitions. |
| [GUI behavior tests](../gui-behavior-tests.md) | Widget messages, focus, layout, scrolling and editor changes. |
| [Desktop window scenarios](../../../tests/native/gui/window.fpas) | Window commands, controlled input, worker wakeups and diagnostics. |
| [Renderer probe](../../pascal/std/ui/gui/renderer-tests.md) | Requested and active renderer, fallback and unavailable renderer errors. |
| [Gallery reference](../../../apps/gui-gallery/tests/cui-reference.fpas) | Screenshots and geometry for fixed views, size and scale. |
| [Game host tests](../../pascal/std/game/testing.md) | Input consumption, step order, pause and replay results. |
| [Event and frame contract](contract.md#acceptance) | Event recipients, action counts, displayed revisions, deferred operations, animation frequency and idle wakeups. |

Record unsupported combinations separately. A skipped probe gives no evidence about the corresponding desktop.
Repeat the same checks after each relevant phase. Investigate differences before replacing reference data.

## Phase 4. Switch applications and tests

1. Switch `Gui.Run` and `Gui.RunWithSubscriptions` to the [FPAS host](host.md).
   Preserve timer schedules, job replies, focus, scroll requests and close confirmation.
   Update the [subscription guide](../../pascal/std/ui/gui/subscriptions.md) and tests for event ordering and shortcut consumption.
   Move `FilesDropped` after widget submission. Test a drop zone and a global subscription in the same view.
   Verify that only unclaimed paths reach the subscription.
2. Move [window commands](../../../src/fpas/std/ui/gui/desktop/host.fpas) and [live resize](../../../src/fpas/std/ui/gui/host/live.fpas) to the window adapter.
   Report the actual backend and renderer in layout observations.
3. Apply the [renderer selection rules](rendering.md#renderer-selection) to the GUI, gallery and renderer probe.
   Update [renderer detection](../../../src/fpas/std/ui/gui/host/renderers.fpas) and `Gui.HasRenderer` for Vulkan and software.
   Replace the Windows Vulkan rejection test with checks for device availability and automatic fallback.
   Remove OpenGL and Direct3D 12 choices, the GUI shader unit, GLSL examples and dedicated OpenGL tests.
4. Move `Std.Test.Gui.RunWindow` to the same host. Keep `Std.Test.Gui.Run` usable without a display.
   Replace gallery calls to app creation, frame execution and screenshots.
   Preserve independent reference checks by driving the CUI core directly for fixed views.
5. Update the [SDK loader test](../../../tests/fpas/compiler/conformance/cli/run.fpas) to check a core export such as `cui_create`.
   Keep the test independent of a display.
6. Run the gallery and a standalone desktop application with an installed SDK outside the checkout.
   Run a game with and without the overlay. Verify that only one native window opens in each case.

Require the [phase 0 scenarios](contract.md#acceptance) to pass on Win32, X11 and Wayland.
Document and test intentional changes from the reference results before switching.
Keep the old app implementation out of the active path during these checks.

## Phase 5. Remove the app layer

The [Wayland build](../../../cmake/cui/wayland.cmake) defines `CUI_NO_APP` and compiles a separate app layer.
The [library entry point](../../../src/bootstrap/gui/library.c) includes that app loop explicitly.
Changing the definition alone leaves those dependencies in place.

1. Remove the [renderer adapter](../../../src/bootstrap/gui/renderer.c) and [OpenGL helper](../../../src/bootstrap/gui/opengl.c)
   from the library and source tree. Keep core inspection available to tests.
2. Remove unused app bindings and window descriptors from the [FPAS bindings](../../../src/fpas/std/ui/gui/host/cui.fpas).
   Check SDK sources, examples, application tests and tools for direct and indirect imports.
3. Define `CUI_NO_APP` for the combined CUI implementation on each target.
   Remove separate app sources, app-only libraries, `FPAS_CUI_BACKEND`, `FPAS_CUI_BACKEND_NOTICES`, `FPAS_CUI_GPU`,
   [portable backend setup](../../../cmake/cui/portable.cmake) (SDL2, SDL3 and GLFW),
   [Wayland backend setup](../../../cmake/cui/wayland.cmake) and the CUI Direct3D 12 and Vulkan backends from the [build](../../../cmake/cui.cmake).
   The [combined source](../../../third-party/cui/upstream/cui.c) includes OpenGL before the `CUI_NO_APP` guard.
   Exclude that renderer when generating the combined source or build the required CUI units separately.
   Keep the core, software renderer, fonts, text shaping and required licenses. FPAS supplies Vulkan.
4. Update the snapshot instructions, build configurations, release packaging and CI matrix.
   Keep upstream files intact when a build definition can omit the app code.
5. Update the GUI, window, renderer, testing and distribution guides.
   Check the agent reference, tooling reference and CLI examples against the published SDK.

## Release checks

- Build a fresh SDK on Windows and Linux. Run quick and full [bootstrap verification](../../pascal/program-structure/build/bootstrap.md).
  Check the workspace and run the reference matrix on Win32, X11 and Wayland.
- Inspect the published library exports with `dumpbin /exports` on Windows and `nm -D --defined-only` on Linux.
  Require the core frame and software renderer functions.
  Reject exports for `cui_app_*`, `cui_gl_*`, `cui_gpu_*` and the removed FPAS renderer and shader helpers.
- Inspect dynamic symbol lookups in FPAS bindings and test sources. Dynamic imports can escape a binary import table check.
  Exclude upstream declarations and inactive implementation text from the dependency count.
- Exercise a clean installation without a second CUI library on the search path.
  Verify desktop startup, editor input, clipboard, resize, idle waiting, worker completion and orderly shutdown.
- Run a window-only application and a game without GUI controls in an isolated installation without CUI.
  Verify both start and close successfully.
