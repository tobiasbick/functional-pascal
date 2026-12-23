# `Std.Graphics.Jpeg`

Decode one [JPEG](https://www.w3.org/Graphics/JPEG/itu-t81.pdf) byte array without a window or graphics device.
Use JPEG for opaque pictures. Choose [PNG](png.md) for a sprite with transparent edges.

## Decode an image

1. Import `Std.Graphics.Jpeg as Jpeg` and `Std.Graphics as G`.
2. Read the file into an `array of uint8`. Limit the file read separately if necessary.
3. Call `Jpeg.Decode(Data, Jpeg.Limits())`. Handle `Ok(Image)` or `Error(Problem)`.
4. Pass the resulting `G.Image` to [`G.Upload`](../graphics.md#supply-pixels) in the renderer scope.

Decode assets before drawing. The decoder returns the complete image after the end marker.
Rows start at the top left. Each pixel has four bytes in red, green, blue and alpha order.
The alpha byte is always 255. The image uses `G.Encoding.Srgb` and has no row padding.

## Accepted profile

| Feature | Accepted values |
| --- | --- |
| Coding | 8-bit Huffman baseline (SOF0) and progressive (SOF2) |
| Components | One grayscale plane or three planes in Y, Cb, Cr order |
| Sampling | 4:4:4, 4:2:2 and 4:2:0 |
| Scans | Interleaved or separate components, spectral selection and successive approximation |
| Entropy data | Byte stuffing, one-bit padding and optional numbered restart markers |
| Tables | Embedded Huffman and quantization tables. Progressive images can use 16-bit quantizers. |

Use a complete file with dimensions in the frame header.
The decoder treats three components as YCbCr. It rejects explicit RGB component identifiers and incompatible Adobe color transforms.
It ignores comments, EXIF orientation, thumbnails and embedded color profiles. Prepare assets for sRGB in the desired orientation.
Arithmetic coding, lossless coding, CMYK, YCCK and 12-bit samples are outside this profile.

The decoder reconstructs each 8 × 8 block with a separable inverse cosine transform.
It rounds and clamps each plane before color conversion.
On each subsampled axis, a centered filter gives three parts to the nearest sample and one to its neighbor.
It repeats edge samples at the boundary. For chroma planes at most two samples wide, it replicates the nearest sample.

## Limits

All three byte limits in `Jpeg.Limits` accept values from 1 through 268435456.

| Field | Default | Storage |
| --- | --- | --- |
| `MaxInputBytes` | 67108864 | Complete file including metadata |
| `MaxBytes` | 67108864 | Four bytes per output pixel |
| `MaxPlaneBytes` | 268435456 | Four coefficient bytes and one reconstructed byte per padded component sample |

Each dimension must be between 1 and 16384 pixels.
The decoder pads each component to complete groups of 8 × 8 blocks according to its sampling factors.
For example, a 17 × 19 image with 4:2:0 sampling uses a 32 × 32 luma plane and two 16 × 16 chroma planes.
The plane budget for this image is 7680 bytes. The output needs 1292 bytes.
Input storage, plane storage and output storage can coexist. Marker payloads, tables and small transform buffers use separate space.
The decoder accepts up to 65536 markers after the start marker, excluding restart markers, and up to 256 scans.

## Handle failures

`JpegError` reports a failure without returning partial pixels.

| Error | Cause |
| --- | --- |
| `InvalidLimits` | A byte limit is zero, negative or above 256 MiB. |
| `LimitExceeded` | A dimension, byte count, marker count or scan count exceeds a limit. |
| `InvalidSignature` | The initial start marker is absent. |
| `Truncated` | The file ends before a required field, entropy byte or marker. |
| `InvalidData` | A marker, segment length, component declaration or image boundary is invalid. |
| `InvalidTable` | A table is missing or malformed. |
| `InvalidScan` | A scan selects invalid components or coefficients, or refines an unavailable bit plane. |
| `InvalidStream` | A code, coefficient run, padding bit or restart sequence is invalid. |
| `Unsupported` | The file uses a feature outside the accepted profile. |

## Source

- [Public API and marker processing](../../../../src/fpas/std/graphics/jpeg.fpas)
- [Limits, errors and frame geometry](../../../../src/fpas/std/graphics/jpeg/model.fpas)
- [Quantization and Huffman tables](../../../../src/fpas/std/graphics/jpeg/tables.fpas)
- [Entropy reader and restart boundaries](../../../../src/fpas/std/graphics/jpeg/bits.fpas)
- [Scan selection and traversal](../../../../src/fpas/std/graphics/jpeg/scans.fpas)
- [Coefficient decoding and refinement](../../../../src/fpas/std/graphics/jpeg/blocks.fpas)
- [Dequantization and inverse transform](../../../../src/fpas/std/graphics/jpeg/transform.fpas)
- [Chroma interpolation and RGBA conversion](../../../../src/fpas/std/graphics/jpeg/color.fpas)
- [Synthetic JPEG segments](../../../../tests/fpas/std/graphics/jpeg/files.fpas)
- [Malformed input and resource limits](../../../../tests/fpas/std/graphics/jpeg/validation.fpas)
- [Independent image references](../../../../tests/fpas/std/graphics/jpeg/reference.fpas)
- [Vulkan upload checks](testing.md#compare-vulkan-pixels)
