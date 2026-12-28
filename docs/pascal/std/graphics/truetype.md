# `Std.Graphics.TrueType`

Load a local static TrueType face and bake a white [RGBA8 image](../graphics.md#supply-pixels).
Store coverage in alpha for normal text. Use a [signed distance field](#scale-text-with-a-distance-field) for large changes in scale.
The loader and rasterizer use FPAS. They need no window, graphics device, external font library or font service.
The SDK includes no font files or prebuilt TrueType atlases.

## Bake a glyph page

Save this program as `page.fpas`. Pass the path of a regular TrueType file.

```pascal
program GlyphPage;

uses Std.Console as Console;
uses Std.Graphics.TrueType as T;
uses Std.Process as Process;

function Page(Path: string): result of (T.Atlas, T.FontError);
requires Path <> '';
ensures (Result: result of (T.Atlas, T.FontError)): not Result.IsOk()
  or Result.Unwrap().Image.IsValid();
begin
  const Bounds: T.Limits := T.Limits();
  const Face: T.Font := try T.LoadFile(Path, Bounds);
  return T.Bake(Face, [32, 65, 86, 196], 24.0, Bounds);
end function;

begin
  const Args: array of string := Process.Arguments();
  if (Args.Length() <> 1) or (Args[0] = '') then
    Console.WriteErrorLn('Supply a TrueType file.');
    Process.SetExitCode(1);
    return;
  end if;

  case Page(Args[0]) of
    when Ok(const Atlas: T.Atlas):
      const A: T.Glyph := Atlas.Glyphs[Atlas.Scalars[65]];
      Console.WriteLn($"glyph={A.Id} width={A.Source.Width} advance={A.Advance}");
    when Error(_):
      Console.WriteErrorLn('Cannot load the font or bake the page.');
      Process.SetExitCode(1);
  end case;
end;

end program;

```

```sh
fpas run page.fpas -- ./face.ttf
```

The example requests space, A, V and Ä at 24 pixels per em.
It prints the glyph ID, ink width and fractional advance for A.
If the face lacks A, the program prints the measurements of glyph zero.

## Load a face

All three routines return `result of (Font, FontError)`. Pass `Limits()` for the default budgets.
A `Font` owns its immutable bytes. The loader closes files before returning.

| Routine | Behavior |
| --- | --- |
| `LoadBytes(Data, Bounds)` | Check an array of bytes without file access. |
| `LoadFile(Path, Bounds)` | Read a regular file in bounded chunks. Reject a final symbolic link or a length change during the read. |
| `LoadSystem(Family, Bounds)` | Find a regular upright local face. Check its family again in the loaded bytes. |

The supported format is a single static face with `glyf` outlines.
Collections, variable fonts, CFF, CFF2 and color fonts are outside this profile.
The loader skips hinting instructions. It does not execute font bytecode.
Use precomposed text. The unit does not shape text, apply ligatures or reorder bidirectional text.

### Local directories

On Windows, search the user directory `%LOCALAPPDATA%\Microsoft\Windows\Fonts`, then `%WINDIR%\Fonts`.
On Linux, search `$XDG_DATA_HOME/fonts`, then `$HOME/.fonts`, then `fonts` below each entry in `$XDG_DATA_DIRS`.
The defaults are `$HOME/.local/share` and `/usr/local/share:/usr/share`.
Ignore relative paths, duplicate roots, missing directories and symbolic links.
On Windows, use drive paths for discovery and skip shares and device prefixes.
Use `LoadFile` for locations known only to a registry, alias or Fontconfig rule.

The search visits entries in ordinal name order and considers regular files with a case-insensitive `.ttf` suffix.
It pairs family and subfamily records by platform, encoding and language. Typographic names take priority.
It compares complete names after trimming, NFC normalization and Unicode case folding.
With style metadata, the face must have weight 400, normal width and upright style.
Otherwise the subfamily must be Regular or Normal.
The first valid match wins. Only the application chooses a fallback.

## Inspect glyphs

| Operation on `Face` | Result |
| --- | --- |
| `Face.GetMetrics()` | Units per em, glyph count, ascent, signed descent and line gap. |
| `Face.GlyphId(Scalar)` | Glyph ID or zero. Format 12 takes priority over format 4. One mapping handles the entire face. |
| `Face.ReadGlyph(Id)` | A result containing an `Outline` with advance, left bearing and closed line or quadratic segments in design units. |
| `Face.Kerning(Left, Right)` | Signed adjustment in design units for two glyph IDs. An absent horizontal format 0 pair gives zero. |

`ReadGlyph` decodes only the requested outline and its components. A malformed outline can fail after a successful load.
The decoder preserves point indices until it has applied component transforms and attachments.
Each `Segment` has a `Start`, a `Finish` and an optional quadratic `Control`. Positive Y points up.
Horizontal metrics use the designated component when `USE_MY_METRICS` applies.
Line metrics use the typographic values when a complete `OS/2` table of version 4 or later requests them.
Otherwise they come from `hhea`.

## Draw a page

For game controls, use [`Std.Game.Ui.FromAtlas`](../game/ui.md#use-a-truetype-atlas) to prepare the asset and typeface together.
For direct drawing, use the following steps.

1. Call `Bake(Face, Scalars, PixelsPerEm, Bounds)` once per face, size and requested set.
   Supply Unicode scalar values as an array of `int64` and a `float64` size from 1 through 16384.
2. Import `Std.Graphics as G`. Call [`G.UploadWithFilter(Renderer, Atlas.Image, G.Filter.Linear)`](../graphics.md#supply-pixels) once per renderer.
3. Look up the glyph ID in `Atlas.Scalars`. Use zero for an unrequested or missing scalar.
   Multiple scalars can use the same entry in `Atlas.Glyphs`. Glyph zero is always present.
4. Start the baseline at the line top plus `Atlas.Baseline`. Advance by `Atlas.LineHeight` between lines.
5. Before each glyph, add any adjustment in `Atlas.Pairs` for `Pair(Left := PreviousId, Right := Id)`.
6. For a nonempty `Glyph.Source`, draw a [quad](../graphics.md#draw-a-frame) with `Shader := Atlas.Image.Shader`.
   Copy `Glyph.Source` in texels. Use `Glyph.Width` and `Glyph.Height` in logical pixels for the destination.
   Add `OffsetX` to the pen and `OffsetY` to the baseline. Positive Y points down.
   Round only the final position. Use the tint for text color.
7. Add `Glyph.Advance` to the pen even if the source is empty. Keep the fractional part for subsequent glyphs.

The coverage rasterizer subdivides quadratic curves to a 0.25 pixel control-point tolerance.
It splits rows at edge endpoints and crossings, then integrates clipped spans with non-zero winding.
The atlas starts at 256 × 256 and doubles each side until all glyphs fit.
Two transparent white texels surround each nonempty rectangle. The source rectangle excludes this padding.
Linear sampling interpolates coverage at the edges without mixing the ink with black or a neighboring glyph.

## Scale text with a distance field

Use `Bake` for text close to its original size. It preserves thin strokes at small scales.
For text that also needs 2× or 4× magnification, call `BakeSdf(Face, Scalars, PixelsPerEm, Settings, Bounds)`.
For example, replace the return statement in [the page example](#bake-a-glyph-page) with
`return T.BakeSdf(Face, [32, 65, 86, 196], 24.0, T.SdfOptions(), Bounds);`.

Both calls return an `Atlas` with the requested logical `PixelsPerEm`.
They use the same fractional advances, bearings, pair adjustments, baseline and line spacing.
`Atlas.Sdf` contains `Some(Settings)` for a signed distance field (SDF) and `None` for coverage.

| `SdfOptions` field | Default | Range | Purpose |
| --- | --- | --- | --- |
| `TexelsPerEm` | 40 | 1 to 16384 | Set the sampling resolution independently of the logical size. |
| `Spread` | 6 | 1 to 128 | Set the distance in texels from the contour to full opacity or transparency. |

The rasterizer measures the shortest distance to the boundary of the filled shape.
It excludes edges inside overlapping contours. Positive distances are inside the shape.
Alpha ranges from 0 at `-Spread` to 255 at `+Spread`. The contour crosses the midpoint.
The source includes the spread. Two additional transparent texels separate it from each neighboring source.
The offsets and whole-pixel destination include the spread and any rounding needed to enclose it.

Keep the returned `G.Encoding.Linear` and `G.Shader.Sdf`. Upload with `G.Filter.Linear`.
The [distance shader](vulkan/shaders.md#reconstruct-distance-coverage) uses the rate of change across screen pixels to reconstruct coverage.
Use `G.Blend.Over` and the desired text color as the tint. The [game UI adapter](../game/ui.md#use-a-truetype-atlas) sets these fields for controls.

## Limits and failures

`Limits.IsValid()` checks the [implementation ceilings](../../../../src/fpas/std/graphics/truetype/limits.fpas).
Each limit must be positive. The byte limit for the atlas covers the returned image.
Geometry, search data, temporary storage and input bytes have separate bounds.

| Budget | Default |
| --- | --- |
| `MaxInputBytes`, `MaxTables`, `MaxGlyphs`, `MaxPairs` | 32 MiB, 128, 65535, 131072 |
| `MaxDirectoryDepth`, `MaxEntries`, `MaxCandidates`, `MaxMetadataBytes` | 16, 32768, 4096, 32 MiB |
| `MaxDepth`, `MaxComponents`, `MaxContours`, `MaxPoints` | 16, 16384, 32768, 262144 |
| `MaxScalars`, `MaxCurveDepth`, `MaxSegments` | 4096, 16, 524288 |
| `MaxWork`, `MaxSide`, `MaxBytes` | 67108864 work units, 4096 pixels, 64 MiB |

`ReadGlyph` uses the limits supplied at load time. Both bake routines share the geometry limits across all unique glyphs.
They count repeated and empty components. They count requested scalars before removing duplicates.
The work budget includes shelf searches, image initialization, edge tests, ordering and pixel visits.
Distance fields also count boundary splits and visits to samples near each visible segment.
The decoder limits transformed coordinates to ±16777216 design units and kerning to 1024 subtables.
Discovery skips a candidate if a family or style name exceeds 2048 UTF-16BE bytes or the names exceed 1 MiB in total.
Repeated references to the same name bytes count separately.

| `FontError` | Meaning |
| --- | --- |
| `InvalidLimits`, `LimitExceeded` | A setting is invalid or an operation exhausted a budget. |
| `Unsupported`, `InvalidTable`, `InvalidGlyph` | The face needs an unsupported feature, a shared table is invalid or glyph decoding failed. |
| `InvalidRequest`, `InvalidFamily` | A scalar, pixel size or distance setting is invalid, or the trimmed family is empty. |
| `IoFailure(Cause)` | An explicit file operation failed with [`Fs.IoError`](../io/fs.md). |
| `IncompleteSearch`, `FamilyNotFound` | An I/O error prevented a complete search, or no regular face matched a complete search. |

If all matching faces fail to load, the search returns the first matching error.

## Measure an atlas

Build the [benchmark](../../../../benchmarks/std/graphics/truetype.fpas) from its [project](../../../../benchmarks/std/graphics/truetype.fpasproj).
Use Arial on Windows or DejaVu Sans on Linux. The font must already be installed.

```sh
bin/fpas build --release benchmarks/std/graphics/truetype.fpasproj .temp-data/font-bench
.temp-data/font-bench
.temp-data/font-bench --sdf
.temp-data/font-bench --frames
.temp-data/font-bench --frames --sdf
FPAS_NATIVE_ARC_STATS=1 FPAS_NATIVE_ARC_STRESS=1 .temp-data/font-bench --during
FPAS_NATIVE_ARC_STATS=1 FPAS_NATIVE_ARC_STRESS=1 .temp-data/font-bench --retained
```

On Windows, use `bin\fpas.exe` and `.temp-data\font-bench.exe`. Set the two environment variables only for the memory runs.
The timing run excludes face loading. It reports the median and range of seven bakes after one warm-up.
The repertoire contains printable ASCII, U+00A0 through U+00FF and U+2013 at 24 pixels per em.
Add `--sdf` to use the default distance settings in any run.

The [frame benchmark](../../../../benchmarks/std/graphics/truetype/frames.fpas) needs a window and Vulkan.
It draws the same three-line label at 0.5×, 1×, 2× and 4× with one draw call.
It measures 61 presented frames after eight warm-up frames at each scale.
`frame_ns` is the median time in `G.Draw`. For `work_ns`, the benchmark subtracts each frame's reported wait time before it takes the median.
Both times include CPU work. Neither measures GPU execution in isolation.

Subtract the retained peak from the during-bake peak to estimate temporary managed bytes.
Both memory runs keep a 16 MiB marker above the startup peak. Only its allocation time differs.
[ARC stress](../../program-structure/compiler/native-heap.md#heap-settings) commits pending releases before allocations.
The difference excludes native allocator overhead and is not process RSS.

## Source

- [Public API](../../../../src/fpas/std/graphics/truetype.fpas), [face and outline types](../../../../src/fpas/std/graphics/truetype/model.fpas) and [limits](../../../../src/fpas/std/graphics/truetype/limits.fpas)
- [Bounded reads](../../../../src/fpas/std/graphics/truetype/sfnt/read.fpas), [table directory](../../../../src/fpas/std/graphics/truetype/sfnt/directory.fpas) and [face validation](../../../../src/fpas/std/graphics/truetype/sfnt/face.fpas)
- [Character maps](../../../../src/fpas/std/graphics/truetype/sfnt/cmap.fpas) and [kerning](../../../../src/fpas/std/graphics/truetype/sfnt/kerning.fpas)
- [File access](../../../../src/fpas/std/graphics/truetype/loading/files.fpas), [root policy](../../../../src/fpas/std/graphics/truetype/loading/roots.fpas), [name records](../../../../src/fpas/std/graphics/truetype/loading/names.fpas) and [search](../../../../src/fpas/std/graphics/truetype/loading/search.fpas)
- [Numbered points](../../../../src/fpas/std/graphics/truetype/outline/raw.fpas), [simple glyphs](../../../../src/fpas/std/graphics/truetype/outline/simple.fpas), [component transforms](../../../../src/fpas/std/graphics/truetype/outline/component.fpas) and [closed paths](../../../../src/fpas/std/graphics/truetype/outline/decode.fpas)
- [Atlas types](../../../../src/fpas/std/graphics/truetype/raster/model.fpas), [curve subdivision](../../../../src/fpas/std/graphics/truetype/raster/flatten.fpas), [shelf packing](../../../../src/fpas/std/graphics/truetype/raster/packing.fpas), [coverage](../../../../src/fpas/std/graphics/truetype/raster/coverage.fpas) and [bake](../../../../src/fpas/std/graphics/truetype/raster/bake.fpas)
- [Edge order and intersections](../../../../src/fpas/std/graphics/truetype/raster/sweep.fpas), [visible boundaries](../../../../src/fpas/std/graphics/truetype/raster/distance.fpas) and [signed distance samples](../../../../src/fpas/std/graphics/truetype/raster/field.fpas)
- [Synthetic files](../../../../tests/fpas/std/graphics/truetype/files.fpas), [outlines](../../../../tests/fpas/std/graphics/truetype/shapes.fpas) and [family records](../../../../tests/fpas/std/graphics/truetype/families.fpas)
- [Table checks](../../../../tests/fpas/std/graphics/truetype/sfnt.fpas), [glyph checks](../../../../tests/fpas/std/graphics/truetype/outlines.fpas) and [corruption tests](../../../../tests/fpas/std/graphics/truetype/corruption.fpas)
- [Directory checks](../../../../tests/fpas/std/graphics/truetype/discovery.fpas) and [installed faces](../../../../tests/fpas/std/graphics/truetype/installed.fpas)
- [Supersampling reference](../../../../tests/fpas/std/graphics/truetype/reference.fpas), [coverage checks](../../../../tests/fpas/std/graphics/truetype/coverage.fpas) and [atlas checks](../../../../tests/fpas/std/graphics/truetype/atlas.fpas)
- [Distance, overlap, layout and budget checks](../../../../tests/fpas/std/graphics/truetype/distance.fpas)
- [Vulkan pixel comparisons](testing.md#compare-vulkan-pixels)
- [Native driver](../../../../tests/native/graphics/truetype.fpas), [private probe](../../../../tests/native/graphics/truetype/probe.fpas) and [probe project](../../../../tests/native/graphics/truetype/probe.fpasproj)
