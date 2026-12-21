# Verify 2D drawing

Run the checks from the repository root with a [current SDK](../../program-structure/bootstrap.md).
On Windows use `bin/fpas.exe`. The default tests require no display or Vulkan loader.

```sh
bin/fpas test tests/fpas/std/graphics-tests.fpasproj
bin/fpas test --filter Tests.Native.Graphics tests/native/native-tests.fpasproj
```

The portable checks cover the corners, margins, cropped grids, zoom and a resize after a click.
They also cover negative coordinates, extreme positions, row padding and limits on allocations and commands.
The native tests build the programs and reject corrupted shader modules.
They check heap limits, memory types, cleanup after a failed binding, texture ownership, invalid commands and delayed destruction.
Simulated driver calls check flush and invalidate order, missing map addresses and cleanup after device loss.
The [private fixture](../ui/window/testing.md) first checks that the installed SDK rejects internal imports.
It builds the probes with a temporary copy of the library.

## Compare Vulkan pixels

Set `FPAS_TEST_VULKAN=yes` on a desktop with Vulkan to run the pixel probe after the build.
Without the variable the test checks compilation and visibility of private units only.

```sh
FPAS_TEST_VULKAN=yes bin/fpas test --filter Tests.Native.Graphics.Renderer.OffscreenPixels tests/native/native-tests.fpasproj
```

In PowerShell, set the variable for this check and restore its previous value afterwards.

```powershell
$previous = $env:FPAS_TEST_VULKAN
try {
    $env:FPAS_TEST_VULKAN = 'yes'
    bin/fpas.exe test --filter Tests.Native.Graphics.Renderer.OffscreenPixels tests/native/native-tests.fpasproj
} finally {
    $env:FPAS_TEST_VULKAN = $previous
}
```

The probe opens a native window for device selection.
It renders to a separate sRGB image and copies the result to a host-visible buffer.
It checks all four channels at every pixel against an independent FPAS rasterizer.
A failure reports the sample coordinates and both RGBA values.

- Compare opaque sRGB texels exactly. Require an exact zero for a fully transparent background.
- Allow a difference of two byte values per channel after blending or linear-to-sRGB conversion.
  The reference rounds to bytes after each layer.
- Compare both orders of two overlapping textures, a transparent edge, a clipped source and a translucent clear.
  Magenta guard columns detect atlas bleed. Two padding bytes separate adjacent rows.
- Test integer scales 1 to 4, zoom, odd margins and cropping.
  Scroll adjacent rectangles across a world coordinate of −1000000000.

Run with the Vulkan validation layer when it is available. The [fixed module checks](vulkan/shaders.md) cover the FPAS shader interface.

## Check the displayed frame

Run the [interactive example](texture.md) and try the pointer controls before and after a resize.
Use the following probe to check the public renderer.

```sh
bin/fpas run tests/native/graphics/texture.fpas
bin/fpas run tests/native/graphics/texture.fpas -- --fullscreen
```

On Linux add `--x11` or `--wayland` after `--` to select a desktop.
The probe uploads eight bytes from two padded rows and checks byte, slot and command limits.
A stale revision must preserve the upload count for the next submission.
A clipped quad produces no draw. A stale ID still fails validation when clipped.
The probe releases, uploads and draws again in the same slot. It reopens the renderer on the same window and rejects the old ID.

`--fullscreen` also switches to borderless mode and back. It leaves the physical display resolution unchanged.
Both frames must draw the same texture without another upload.
On Wayland, the probe waits for the mapped surface to enter its output.
Check the final line for `texture lifecycle passed`.

## Source

- [Portable graphics test project](../../../../tests/fpas/std/graphics-tests.fpasproj)
- [Grid and pointer tests](../../../../tests/fpas/std/graphics/coordinates.fpas)
- [Image and budget tests](../../../../tests/fpas/std/graphics/images.fpas)
- [Native test entry points](../../../../tests/native/graphics/renderer.fpas)
- [Shader mutations](../../../../tests/native/graphics/shaders.fpas)
- [Memory and resource checks](../../../../tests/native/graphics/resources.fpas)
- [Heap limits and partial allocation checks](../../../../tests/native/graphics/allocations.fpas)
- [Coherent and noncoherent mapping checks](../../../../tests/native/graphics/mapping.fpas)
- [Pixel probe project](../../../../tests/native/graphics/pixels.fpasproj)
- [Offscreen target and readback](../../../../tests/native/graphics/pixels.fpas)
- [Reference rasterizer](../../../../tests/native/graphics/reference.fpas)
- [Public texture lifetime probe](../../../../tests/native/graphics/texture.fpas)
