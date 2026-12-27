# `Std.Graphics.Png`

Decode one [PNG](https://www.w3.org/TR/png-3/) byte array without a window or a graphics driver.
Use [Sunset Harbor](harbor.md) to load an atlas and upload it once.

## Decode an image

1. Import `Std.Graphics.Png as Png` and `Std.Graphics as G`.
2. Read the file into an `array of uint8`. Bound the file read separately when necessary.
3. Call `Png.Decode(Data, Png.Limits())`. Handle `Ok(Image)` or `Error(Problem)`.
4. Pass the resulting `G.Image` to [`G.Upload`](../graphics.md#supply-pixels) in the renderer scope.

The result has tightly packed RGBA8 rows, starting at the top left. The decoder retains the scaled color even at zero alpha.
The decoder labels the bytes as sRGB. It does not convert embedded color profiles or apply gamma corrections.
Use assets prepared for sRGB. Use raw [linear images](../graphics.md#supply-pixels) for linear data.

## Choose a static PNG

The decoder reads sequential and [Adam7](https://www.w3.org/TR/png-3/#8Interlace) images for every combination in this table.

| Color type | Bits per sample or index | RGBA8 conversion |
| --- | --- | --- |
| 0. Grayscale | 1, 2, 4, 8, 16 | Copy gray to all three color channels. Apply the optional gray key. |
| 2. RGB | 8, 16 | Apply the optional RGB key. |
| 3. Indexed | 1, 2, 4, 8 | Read RGB from the palette and alpha from the optional transparency table. |
| 4. Grayscale with alpha | 8, 16 | Copy gray to all three color channels and retain alpha. |
| 6. RGBA | 8, 16 | Retain all four channels. |

Scale samples to 0 through 255 and round to the nearest integer. For a 16-bit value, use `(value + 128) div 257`.
The decoder compares [transparency keys](https://www.w3.org/TR/png-3/#11tRNS) before scaling. It ignores unused high bits in the key.
A matching pixel gets alpha 0. Other pixels without explicit alpha get 255.

An indexed image requires a `PLTE` chunk with 1 through `2^depth` RGB triples.
An optional `tRNS` chunk supplies one alpha byte for each of the first palette entries.
The remaining entries are opaque. RGB and RGBA images can include a suggested palette.
Grayscale images cannot include a palette. Images with an alpha channel cannot include a transparency key.

## Bound the work

| Field of `Png.Limits` | Default | Accepted values |
| --- | --- | --- |
| `MaxInputBytes` | 67108864 | 1 to 268435456 bytes for the whole file |
| `MaxBytes` | 67108864 | 1 to 268435456 bytes for the returned RGBA pixels |

`Limits.IsValid()` checks the settings. Each axis is limited to 16384 pixels. A file can contain at most 65536 chunks.
The decoder checks the dimensions before multiplication. It requires `4 * width * height` bytes of output budget.
The caller owns the input. The decoder also stores the joined compressed data, the exact expanded stream and decoder state.
The two scratch rows use at most 262160 bytes together, including one zero pixel before each row.
The palette and alpha table use at most 1024 payload bytes.
The output limit does not include these temporary allocations.
These bounds are independent of the renderer texture budget.

## Validation

Check the signature, chunk names, reserved bit, lengths and CRC-32 over each type and payload.
Require one 13-byte `IHDR` first, consecutive `IDAT` chunks and an empty final `IEND` with no trailing data.
Check the position and contents of the palette, sRGB intent and transparency data.
Skip other ancillary metadata after checking its envelope and checksum. Reject animation chunks and unknown critical chunks.

Join the image data into one [zlib stream](../compress/deflate.md).
Count one pass for a sequential image. For Adam7, skip each pass with no columns or no rows.
Round the number of bits in each pass row up to whole bytes. Add one filter byte per row.
Require the expanded length to match the sum over all passes.
Reverse None, Sub, Up, Average or Paeth on packed bytes with modulo-256 addition.
Use the pixel size rounded up to whole bytes for the left neighbor.
Reset the previous row at each pass. Use zero for neighbors outside that pass.
On x86-64, for rows of at least 256 bytes, `Groups` copies unfiltered bytes or adds the previous row for `Up`.
The helper processes a multiple of 32 bytes. It uses 32-byte groups with [AVX2](../../program-structure/compiler/fpasm.md#cpu-variants) and 16-byte groups with SSE2.
Shorter rows and the last 0 to 31 bytes use a local 16-byte loop and scalar reads.
`Sub`, `Average` and `Paeth` read reconstructed bytes from the same row and keep their original order.
The [filter comparison](../../program-structure/compiler/fpasm-benchmarks.md) measures each case separately.
Select the left, upper or upper-left neighbor in that order for Paeth ties.
Read packed samples from the most significant bits first. Ignore unused bits at the end of each row.
Place each pixel at its final position in the output.
Return an image only after all checks succeed.

| `Png.PngError` | Cause |
| --- | --- |
| `InvalidLimits` | An invalid caller bound |
| `LimitExceeded` | The file, chunk count, dimensions or RGBA output exceed a bound |
| `InvalidSignature` | A missing or incorrect signature |
| `InvalidChunk` | A malformed chunk, illegal color type or depth, invalid table or incorrect chunk order |
| `InvalidChecksum` | A chunk CRC mismatch |
| `Unsupported` | An unknown critical chunk, animation, compression method, filter method or interlace mode |
| `InvalidStream` | An invalid zlib header, dictionary request, DEFLATE error, wrong output length, trailing bytes or bad Adler-32 |
| `InvalidFilter` | A scanline filter byte outside 0 to 4 |
| `InvalidPaletteIndex` | A decoded index outside the supplied palette |

## Source

- [Public decoder](../../../../src/fpas/std/graphics/png.fpas)
- [Limits, errors and image metadata](../../../../src/fpas/std/graphics/png/model.fpas)
- [Chunk parser](../../../../src/fpas/std/graphics/png/chunks.fpas)
- [Row reconstruction](../../../../src/fpas/std/graphics/png/rows.fpas)
- [Checked x86-64 filters](../../../../src/fpas/std/graphics/png/x64.fpasm) and [portable filters](../../../../src/fpas/std/graphics/png/portable.fpas)
- [Portable decoder tests](../../../../tests/fpas/std/graphics/png.fpas)
- [Test file builder](../../../../tests/fpas/std/graphics/png/files.fpas)
- [Color profiles and scan orders](../../../../tests/fpas/std/graphics/png/profiles.fpas)
- [Sample precision, palette and pass limits](../../../../tests/fpas/std/graphics/png/samples.fpas)
- [Vulkan comparison with a direct atlas upload](testing.md#compare-vulkan-pixels)
