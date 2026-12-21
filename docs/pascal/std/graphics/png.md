# `Std.Graphics.Png`

Decode one [PNG](https://www.w3.org/TR/png-3/) byte array without a window or a graphics driver.
Use [Sunset Harbor](harbor.md) to load an atlas and upload it once.

## Decode an image

1. Import `Std.Graphics.Png as Png` and `Std.Graphics as G`.
2. Read the file into an `array of uint8`. Bound the file read separately when necessary.
3. Call `Png.Decode(Data, Png.Limits())`. Handle `Ok(Image)` or `Error(Problem)`.
4. Pass the resulting `G.Image` to [`G.Upload`](../graphics.md#supply-pixels) in the renderer scope.

The result has tightly packed RGBA8 rows, starting at the top left. The decoder preserves RGB bytes even at zero alpha.
It accepts non-interlaced, 8-bit RGB and RGBA. RGB pixels get alpha 255 unless they match a `tRNS` color key.
The decoder labels the bytes as sRGB. It does not convert embedded color profiles or apply gamma corrections.
Use assets prepared for sRGB. Use raw [linear images](../graphics.md#supply-pixels) for linear data.

## Bound the work

| Field of `Png.Limits` | Default | Accepted values |
| --- | --- | --- |
| `MaxInputBytes` | 67108864 | 1 to 268435456 bytes for the whole file |
| `MaxBytes` | 67108864 | 1 to 268435456 bytes for the returned RGBA pixels |

`Limits.IsValid()` checks the settings. Each axis is limited to 16384 pixels. A file can contain at most 65536 chunks.
The decoder checks the dimensions before multiplication. It requires `4 * width * height` bytes of output budget.
The caller owns the input. Temporary storage also includes the compressed image data, the filtered rows and decoder state.
These bounds are independent of the renderer texture budget.

## Validation

Check the signature, chunk names, reserved bit, lengths and CRC-32 over each type and payload.
Require one 13-byte `IHDR` first, consecutive `IDAT` chunks and an empty final `IEND` with no trailing data.
Check the position and contents of an optional suggested palette, sRGB intent and RGB transparency key.
Skip other ancillary metadata after checking its envelope and checksum. Reject animation chunks and unknown critical chunks.

Join the image data into one [zlib stream](../compress/deflate.md).
The expanded length must be `height * (1 + width * channels)`, including the filter byte at each row start.
Reverse None, Sub, Up, Average or Paeth one byte at a time with modulo-256 addition.
Use zero for neighbors outside the image. Select the left, upper or upper-left neighbor in that order for Paeth ties.
Return an image only after all checks succeed.

| `Png.PngError` | Cause |
| --- | --- |
| `InvalidLimits` | An invalid caller bound |
| `LimitExceeded` | The file, chunk count, dimensions or RGBA output exceed a bound |
| `InvalidSignature` | A missing or incorrect signature |
| `InvalidChunk` | A malformed chunk or invalid order |
| `InvalidChecksum` | A chunk CRC mismatch |
| `Unsupported` | An unsupported critical chunk, animation, color type, bit depth, compression, filter method or interlace mode |
| `InvalidStream` | An invalid zlib header, dictionary request, DEFLATE error, wrong output length, trailing bytes or bad Adler-32 |
| `InvalidFilter` | A scanline filter byte outside 0 to 4 |

## Source

- [Public decoder](../../../../src/fpas/std/graphics/png.fpas)
- [Limits, errors and image metadata](../../../../src/fpas/std/graphics/png/model.fpas)
- [Chunk parser](../../../../src/fpas/std/graphics/png/chunks.fpas)
- [Row reconstruction](../../../../src/fpas/std/graphics/png/rows.fpas)
- [Portable decoder tests](../../../../tests/fpas/std/graphics/png.fpas)
