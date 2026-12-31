# Build the CUI library

The [native builder](../../../../src/fpas/compiler/compiler/cli/commands/sdk/native.fpas) produces one core-only CUI shared library (`cui.dll` or `libcui.so`) per target.
The library contains the CUI core, the software rasterizer, and the FPAS layout inspection helpers.
It contains no window backend, no OpenGL renderer, no Direct3D 12 renderer, and no CUI Vulkan renderer.

Desktop applications select Win32, X11, or Wayland at runtime through [`Std.Ui.Window`](../../std/ui/window.md).
Each window draws with FPAS Vulkan or the CUI software rasterizer. See [window renderers](../../std/ui/gui/renderers.md).

## Core-only build

The [core generator](../../../../src/fpas/compiler/compiler/cli/commands/sdk/cui/core.fpas) reads the [upstream source](../../../../third-party/cui/upstream/cui.c).
It checks the renderer and application markers before it writes `cui_core.c` without `cui_render_gl.c`.
The [library source](../../../../src/cui/library.c) includes this file and [src/cui/inspection.c](../../../../src/cui/inspection.c).
The [browser build](../compiler/web.md#test-the-browser-host) uses the same generator.

The build defines `CUI_NO_APP`, `CUI_SHARED`, `CUI_BUILDING`, and `CUI_TEXT_SHAPING`.

## Link dependencies

| Platform | CUI shared library links against | Excluded libraries |
| --- | --- | --- |
| Windows | Default system CRT and `kernel32` | `user32`, `gdi32`, `opengl32`, `d3d12`, and other window or GPU libraries |
| Linux | `-pthread` and `-lm` | X11, Wayland, `libdl`, OpenGL, and Vulkan |

On Linux, the linker uses the system library paths without an embedded search path.
Desktop applications load window-system and Vulkan libraries at runtime only when used.

## Build and verify

Use the [bootstrap prerequisites](bootstrap.md) for your host.
Build CUI and the SDK with `./bootstrap.sh` on Linux or `.\bootstrap.ps1` on Windows.
The SDK contains the shared library in `bin/`.
Keep the library and compiler from the same [CUI snapshot](../../../../third-party/cui/UPSTREAM.md).
Run the [renderer probe](../../std/ui/gui/renderer-tests.md) to check runtime backend and renderer selection.

## Bundled licenses

The SDK build copies the CUI license notices to `bin/LICENSE/` and includes them in [release archives](distribution.md#release-archives).

- `LICENSE-CUI.txt`
- `LICENSE-Geist.txt`
- `LICENSE-Inter.txt`
- `LICENSE-Lucide.txt`
- `LICENSE-stb.txt`
- `LICENSE-Unicode.txt`
