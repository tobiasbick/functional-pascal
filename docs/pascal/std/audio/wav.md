# Decode WAV audio

[`Std.Audio`](../audio.md) reads WAV files with the same FPAS decoder for complete clips and positional reads.
The file signature selects the format. A file name extension does not determine the format.

## Load a complete clip

Call `Clip.Load(Path, Limits())` for a file or `Clip.Decode(Data, Limits())` for a byte array.
Both operations return a `Clip` at its original sample rate.
`Clip.Load` closes its input on success and on failure.

`Limits.MaxClipBytes` defaults to 16777216 bytes. It accepts 1 through 268435456 bytes.
The decoder checks `Frames * Channels * 4` against this limit before allocating the sample array.
The limit covers decoded samples. Source bytes, input buffers and caller-owned copies use separate storage.
If decoding fails, the caller receives an error without a partial clip.

## Read by frame

1. Open a regular file with [`File.OpenRead`](../io/fs/file.md). Bind the reader with `using const`.
2. Call `Stream.FromFile(Input)`. Keep `Input` open and unchanged while the stream or a copy is in use.
3. Read `SourceFormat()` and `Frames()`. The decoder inspects the headers without loading the audio payload.
4. Call `Read(First, Count)` with an absolute zero-based source frame and a count from 1 to 8192.
5. Advance by the returned `Clip.Frames()`. Use a different `First` to seek.

A request near the end returns only the remaining frames. A read at the exact end succeeds with zero frames.
A negative start or a start past the end returns `InvalidRange`. Reads leave the file cursor unchanged.
Use `Stream.Load(Bounds)` to decode the same source as one clip.
The [example](examples.md#inspect-an-audio-file) streams into a bounded [PCM feed](mixer.md#supply-a-feed).

For other seekable storage use `Stream.Open(Size, ReadAt)`.
Supply the exact byte count and an [escaping function](../../language/functions/closures.md#callback-lifetimes).
The `Reader` takes `Offset: uint64` and `MaxBytes: uint64`.
Return a `result of [array of uint8, Fs.IoError]`. Return empty data only at end of input.
The decoder requests at most 65536 bytes at once. It joins short reads, including splits inside a sample.
It calls the reader synchronously during inspection or decoding. The mixer never calls the reader.

## Accepted profile

Check the [RIFF container](https://learn.microsoft.com/en-us/windows/win32/xaudio2/resource-interchange-file-format--riff-)
and the `WAVE` form type. The little-endian RIFF length must cover exactly the rest of the file.
Accept up to 65536 chunks. Require one `fmt ` chunk before one nonempty `data` chunk.
Skip other chunks by their checked sizes. Include one pad byte for each odd payload length.
Inspect the remaining chunks after the audio data to detect duplicate headers or payloads.

Check the [format fields](https://learn.microsoft.com/en-us/windows/win32/api/mmreg/ns-mmreg-waveformatex).
Accept one or two channels with 1 to 384000 frames per second.
The block alignment must equal the number of bytes in one frame.
The byte rate must equal sample rate times block alignment. Require an integral number of frames.

| Encoding | Stored value | Conversion to `float32` |
| --- | --- | --- |
| PCM 8 | Unsigned | Subtract 128 and divide by 128. |
| PCM 16 | Signed | Divide by 32768. |
| PCM 24 | Signed | Divide by 8388608. |
| PCM 32 | Signed | Divide by 2147483648. Round to the nearest representable sample. |
| IEEE float 32 | Binary32 | Preserve finite values, including amplitudes above 1. Reject infinity and NaN with [`C.ToFloat32`](../interop-c.md#raw-floats). |

Use format tag 1 for PCM or 3 for IEEE float.
The decoder accepts a 16-byte format or an 18-byte format with a zero extension size.
For [extensible WAV](https://learn.microsoft.com/en-us/windows/win32/api/mmreg/ns-mmreg-waveformatextensible),
use a 40-byte format with a 22-byte extension and the PCM or IEEE float subtype.
The valid bit count must match the container width. Use channel mask 0, 4 for mono or 3 for stereo.
Other channel mappings, compressed WAV, RIFX and RF64 are outside this profile.

## Errors

| `AudioError` | Cause |
| --- | --- |
| `Io(Cause)` | A file operation or the supplied reader failed. Inspect [`Fs.IoError`](../io/fs.md). |
| `UnknownFormat` | An unknown signature or RIFF form |
| `Unsupported` | An unsupported encoding, extension, rate or channel layout |
| `Truncated` | Missing bytes in a header, payload or padding |
| `InvalidData` | Inconsistent sizes, duplicate fields, partial frames, an invalid chunk order or a reader that returns too many bytes |
| `NonFinite` | A NaN or infinite sample |
| `InvalidOptions` | An invalid decoded byte limit |
| `LimitExceeded` | The file exceeds the chunk count or the clip exceeds its decoded byte budget. |
| `InvalidRange` | An invalid frame position or read count |

## Source

- [Stream and clip operations](../../../../src/fpas/std/audio/sources.fpas)
- [Container and format checks](../../../../src/fpas/std/audio/wav/header.fpas) read little-endian fields with [`Std.Bytes.Binary`](../bytes/binary.md).
- [Sample conversion](../../../../src/fpas/std/audio/wav/samples.fpas) reads little-endian float samples with [`Std.Bytes.Binary`](../bytes/binary.md).
- [Integer PCM on x86-64](../../../../src/fpas/std/audio/wav/x64.fpasm) moves the sign bit to bit 31.
  For unsigned 8-bit data, it first toggles bit 7 to remove the bias.
  It converts the signed word to `float32` and scales by 2⁻³¹.
- The [portable decoder](../../../../src/fpas/std/audio/wav/portable.fpas) scales each integer by the range for its sample width.
  The [comparison tests](../../program-structure/compiler/fpasm-tests.md#compare-sdk-routines) run both decoders on each host.
