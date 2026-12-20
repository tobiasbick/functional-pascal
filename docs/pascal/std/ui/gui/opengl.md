# OpenGL fragment shaders

Use `Std.Ui.Gui.OpenGl.Render` to generate an image from a trusted GLSL function.
Call it on the main OS thread. The function compiles the shader, draws a rectangle and reads the pixels back.
Keep the result when the inputs stay the same. Each call compiles a new program.

## Render an image

Use an SDK with a matching CUI library. The window backend needs a display even for a hidden window.
Save this program as `gradient.fpas` in an empty directory.

```pascal
program Gradient;

uses Std.Console as Console;
uses Std.Ui.Gui.Disclosure as Images;
uses Std.Ui.Gui.OpenGl as Gl;

begin
  const Source: string := 'vec4 shade(vec2 uv) { return vec4(uv, seconds, 1.0); }';
  const Picture: Images.Pixels := Gl.Render(Source, 64, 32, 0.5).Unwrap();
  Console.WriteLn($"RGBA bytes: {Picture.Data.Length()}");
end;

end program;

```

Run `fpas run gradient.fpas`. With an OpenGL context, the program prints `RGBA bytes: 8192`.
Pass the result to the loader of [View.Image](widgets/image.md) to display it.

## Shader inputs

Define `vec4 shade(vec2 uv)`. The SDK supplies the version, uniforms and `main` function.
Use GLSL 330 core or GLSL ES 300, according to the active context.

| Input | Meaning |
| --- | --- |
| `uv` | Normalized pixel center. The origin is at the top left. The vertical coordinate increases downward. |
| `uniform vec2 resolution` | Width and height in pixels. Each dimension must be between 1 and 4096. |
| `uniform float seconds` | Nonnegative elapsed time from the caller. |

Return straight RGBA components in the range 0 to 1.
The [Pixels record](widgets/image.md#example) contains four bytes per pixel in row order, starting at the top left.
The shader runs in a separate framebuffer. Its output does not replace the window contents.

## Choose a context

Before [Gui.Run](host.md), the SDK opens a hidden CUI window and releases its context before returning.
For several images, call `Gl.WithContext(Draw)` on the main thread before you open a window.
Supply a function `Draw` with no parameters that returns a value of type `T`.
All `Gl.Render` calls inside `Draw` share one private context.
`WithContext` releases it and returns `Ok` with the value from `Draw`.
If another window or context is active, it returns `Error(Gl.RenderError.Unavailable)` without calling `Draw`.
Do not open a window inside `Draw`.

Inside an OpenGL window, the call uses that window's context and restores the CUI drawing state.
Set `Renderer := Gui.Renderer.OpenGl` in `Gui.Options` to require OpenGL.
To display a generated image in a software or platform GPU window, generate it before opening the window.

## Handle errors

Check the result before calling `Unwrap` when OpenGL is optional.

| RenderError | Cause |
| --- | --- |
| `InvalidSize` | A dimension is outside the supported range. |
| `InvalidSource` | The source is empty, contains a NUL byte or exceeds the signed 32-bit byte limit. |
| `Unavailable` | Context creation failed, the driver lacks required functions or the active window uses another renderer. |
| `Compilation(Log)` | Shader compilation or linking failed. The diagnostic includes up to 4095 bytes of driver output in ASCII. |
| `DrawFailed` | OpenGL could not render or read back the pixels. |

## Verification

Run `fpas run tests/native/gui/opengl.fpas` from the repository root.
The [test program](../../../../../tests/native/gui/opengl.fpas) checks pixel order, uniforms, context reuse and recovery after a shader compiler error.
Set `CUI_RENDERER=software` and run `fpas run tests/native/gui/opengl.fpas -- unavailable` to check the unavailable context.

[FPAS API](../../../../../src/fpas/std/ui/gui/opengl.fpas) ·
[OpenGL adapter](../../../../../src/bootstrap/gui/opengl.c)
