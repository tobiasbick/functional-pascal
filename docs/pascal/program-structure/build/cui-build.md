# Build the CUI library

The [FPAS build](../../../../cmake/cui.cmake) selects one window backend per SDK.
The backend creates windows and translates input.
Each window can select a [renderer](../../std/ui/gui/renderers.md) to draw its contents.
Every configuration includes the software and OpenGL renderers.

| `FPAS_CUI_BACKEND` | Host | Build dependencies | Extra renderer with `FPAS_CUI_GPU=ON` |
| --- | --- | --- | --- |
| `native` (default) | Windows or Linux | Same as `win32` or `x11` | Direct3D 12 or Vulkan |
| `win32` | Windows | Windows SDK and MSVC | Direct3D 12 |
| `x11` | Linux | X11 development files | Vulkan |
| `wayland` | Linux | [Wayland development files](#wayland) | Vulkan |
| `sdl2` | Windows or Linux | SDL2 | None |
| `sdl3` | Windows or Linux | SDL3 | None |
| `glfw` | Windows or Linux | GLFW 3 | None |

## Configure and publish

Use the [bootstrap prerequisites](bootstrap.md) for your host.
On Linux, only the X11 backend requires the X11 development files directly.
Choose a separate build directory for each configuration.
For example, build the platform GPU renderer with the default window backend.

```sh
cmake -S . -B .bootstrap/gpu -DCMAKE_BUILD_TYPE=Release -DFPAS_CUI_GPU=ON
cmake --build .bootstrap/gpu --config Release --target fpas
```

The `fpas` target publishes the SDK to `bin/`.
Use the `cui` target to build only the library in the build directory.
For a [release archive](distribution.md#release-archives), configure the driver's build directory with the required CUI options.
Use `.bootstrap/build/linux` on Linux or `.bootstrap/build/windows` on Windows. Run `./build.sh dist` or `.\build.ps1 dist` from the checkout.
Keep the library and compiler from the same [CUI snapshot](../../../../third-party/cui/UPSTREAM.md).
Run the [renderer probe](../../std/ui/gui/renderer-tests.md) to check the selected backend and renderer.

The `FPAS_CUI_GPU` option defaults to `OFF`.
On Windows, the Direct3D 12 renderer uses the Windows SDK libraries for D3D12, DXGI and shader compilation.
On Linux, install the Vulkan development files and loader.
The renderer requires a Vulkan 1.3 device with dynamic rendering and timeline semaphores.
The build uses the SPIR-V shaders in the snapshot.
Select the platform renderer in the application to use it.

## Wayland

The [Wayland build](../../../../cmake/cui/wayland.cmake) uses `pkg-config` to locate
`wayland-client`, `wayland-egl`, `wayland-cursor`, `xkbcommon` and `wayland-protocols` 1.31 or later.
Install `wayland-scanner` to generate the protocol headers and client code.
Run applications in a Wayland session.

```sh
cmake -S . -B .bootstrap/wayland -DCMAKE_BUILD_TYPE=Release -DFPAS_CUI_BACKEND=wayland -DFPAS_CUI_GPU=ON
cmake --build .bootstrap/wayland --config Release --target fpas
```

CUI uses EGL for OpenGL and shared memory for software rendering.
The compositor places the windows.
The Wayland backend does not implement input methods, dead keys or file drops.

## SDL and GLFW

Install the selected library's CMake package.
The [backend configuration](../../../../cmake/cui/portable.cmake) uses `SDL2`, `SDL3` or `glfw3`.
Set `CMAKE_PREFIX_PATH` to the installation prefix if CMake cannot locate the package.
For example, select SDL3.

```sh
cmake -S . -B .bootstrap/sdl3 -DCMAKE_BUILD_TYPE=Release -DFPAS_CUI_BACKEND=sdl3
cmake --build .bootstrap/sdl3 --config Release --target fpas
```

Windows builds require a static CMake target with a matching MSVC runtime.
Use `SDL2::SDL2-static`, `SDL3::SDL3-static` or static `glfw`.
For a Release build with the default FPAS settings, build the dependency with the static `/MT` runtime.
On Linux, keep the selected shared libraries available on the target system.
These backends support the two standard renderers. Leave `FPAS_CUI_GPU` off.
If the SDL3 OpenGL probe fails under Xvfb, set `SDL_VIDEO_FORCE_EGL=1` for that run and retry.

The SDK build copies the bundled CUI notices.
For a distribution with a static backend, also include the notices from the exact package you linked.
SDL2 and SDL3 supply `LICENSE.txt`. GLFW supplies `LICENSE.md`.
Set `FPAS_CUI_BACKEND_NOTICES` to a list of notice files with distinct file names, separated by semicolons.
For example, add `-DFPAS_CUI_BACKEND_NOTICES=/path/to/SDL3/LICENSE.txt` to the configure command.
The build copies the files into `LICENSE/` and includes them in the release archive.
