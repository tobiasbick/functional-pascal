# Build the CUI library

The [FPAS build](../../../../cmake/cui.cmake) produces one core-only CUI shared library (`cui.dll` or `libcui.so`) per target.
The library contains the CUI core, the software rasterizer, and the FPAS layout inspection helpers.
It contains no window backend, no OpenGL renderer, no Direct3D 12 renderer, and no CUI Vulkan renderer.

Desktop applications select Win32, X11, or Wayland at runtime through [`Std.Ui.Window`](../../std/ui/window.md).
Each window draws with FPAS Vulkan or the CUI software rasterizer. See [window renderers](../../std/ui/gui/renderers.md).

## Core-only build

At build time, [cmake/cui.cmake](../../../../cmake/cui.cmake) runs [cmake/cui-core.cmake](../../../../cmake/cui-core.cmake).
The script reads the unchanged [upstream amalgamation](../../../../third-party/cui/upstream/cui.c) and writes `cui_core.c` into the build directory without `cui_render_gl.c`.
CMake compiles [src/bootstrap/gui/library.c](../../../../src/bootstrap/gui/library.c), which includes `cui_core.c` and [src/bootstrap/gui/inspection.c](../../../../src/bootstrap/gui/inspection.c).

The build defines `CUI_NO_APP`, `CUI_SHARED`, `CUI_BUILDING`, and `CUI_TEXT_SHAPING`.
The CUI build has no window backend or GPU CMake options.
`FPAS_CUI_BACKEND`, `FPAS_CUI_GPU`, `FPAS_CUI_BACKEND_NOTICES`, `cmake/cui/portable.cmake`, `cmake/cui/wayland.cmake`, SDL2, SDL3, GLFW, Direct3D 12, and the CUI Vulkan backend are removed.

## Link dependencies

| Platform | CUI shared library links against | Excluded libraries |
| --- | --- | --- |
| Windows | Default system CRT and `kernel32` | `user32`, `gdi32`, `opengl32`, `d3d12`, and other window or GPU libraries |
| Linux | `Threads::Threads` and `m` | X11, Wayland, `libdl`, OpenGL, and Vulkan |

On Linux, CUI sets `SKIP_BUILD_RPATH` so the packaged library stores no build-host paths.
Desktop applications load window-system and Vulkan libraries at runtime only when used.

## Build and verify

Use the [bootstrap prerequisites](bootstrap.md) for your host.
Build CUI and the SDK with `./bootstrap.sh` on Linux or `.\bootstrap.ps1` on Windows.
For a direct CMake build, run the following commands.

```sh
cmake -S . -B .bootstrap -DCMAKE_BUILD_TYPE=Release
cmake --build .bootstrap --config Release --target fpas
```

The `fpas` target publishes the SDK and the CUI shared library to `bin/`.
Use the `cui` target to build only the shared library in the build directory.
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
