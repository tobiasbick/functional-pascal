# FLAC clips and streams

Use [`Std.Audio`](../audio.md) to play native [FLAC](https://www.rfc-editor.org/rfc/rfc9639.html) files.
The decoder recognizes the four bytes `fLaC` at offset zero. The file extension has no effect.

- Use `Clip.Load(Path, Limits())` or `Clip.Decode(Data, Limits())` for short sounds.
  The default 16 MiB limit applies to decoded `float32` samples.
- Use `Stream.FromFile(Input)` to read a range. Keep the file open for the life of the stream.
  For a custom byte source, use [`Stream.Open(Size, ReadAt)`](wav.md#read-by-frame).
- Use [`PlayStream`](session.md#stream-an-audio-file) for music.
  The decoder thread keeps the current block for successive requests.

## Accepted profile

Supply a single native stream with one or two channels, 4 to 32 bits per sample and a rate from 1 to 384000 Hz.
Keep the rate, channel count and precision constant. Ogg FLAC and files with a leading ID3 tag are outside this profile.

The decoder accepts fixed and variable block sizes.
It reads constant and verbatim subframes, fixed predictors of orders 0 to 4 and linear predictors of orders 1 to 32.
It supports wasted bits, both partitioned Rice methods and uncompressed residuals.
Stereo can use independent channels, left and side, side and right, or mid and side.

The decoder restores signed integers before it divides each sample by `2^(bits - 1)`.
A 32-bit stereo source can require 33 bits for the difference channel.
The public PCM array contains interleaved `float32` samples. Conversion can round low bits above 24 bits of precision.

## Seek and verify

Count source frames from zero. Each frame contains one sample per channel.
For example, `Stream.Read(48000, 240)` starts at one second in a 48 kHz file and returns up to 5 ms.
The decoder uses seek points when available. It searches large gaps by byte position and decodes from a preceding frame.
A loop can start or end inside an encoded frame.

Opening a stream reads the metadata and the first frame header.
If STREAMINFO gives no total frame count, the decoder scans the audio to compute it before playback.
This can delay startup. The scan discards completed blocks.

Each decoded frame must pass the header CRC-8 and frame CRC-16 checks.
A single read of the complete track also checks the STREAMINFO MD5 digest of the original PCM if the digest is nonzero.
A sequence of partial reads does not check the whole-track digest.
Use a complete decode to check the entire file. A successful open alone cannot detect corruption in later frames.
A [session](session.md#stream-an-audio-file) reports a decoding failure for the affected voice.

## Limits

| Resource | Limit |
| --- | --- |
| Encoded file | 4294967295 bytes |
| Metadata blocks | 65536 including STREAMINFO |
| Vorbis comment fields | 65536 |
| Retained seek points | 65536. The decoder samples larger tables at regular intervals. |
| Encoded input | 64 KiB reads and a window that can grow to 16 MiB for a large frame |
| Decoded block | 65535 PCM frames |

The decoder skips ancillary payloads such as cover art. It does not expose tags or pictures.
The [clip and stream limits](../audio.md) also apply.

## Tests

Run the [audio tests](testing.md).

- [Generated signals](../../../../tests/fpas/std/audio/flac/signal.fpas) and [sample checks](../../../../tests/fpas/std/audio/flac/samples.fpas) cover signed extremes, short reads, seek points, unknown length and digest verification.
- [Block tests](../../../../tests/fpas/std/audio/flac/blocks.fpas) cover prediction, residuals and seeks without a table.
- [Invalid inputs](../../../../tests/fpas/std/audio/flac/validation.fpas) cover truncation, checksums and inconsistent metadata.
- [Playback tests](../../../../tests/fpas/std/audio/flac/playback.fpas) cover loops, seeks, cancellation, failure isolation and optional device output.

## Implementation

- [Metadata](../../../../src/fpas/std/audio/flac/metadata.fpas) and [tag bounds](../../../../src/fpas/std/audio/flac/tags.fpas)
- [Frame headers and CRCs](../../../../src/fpas/std/audio/flac/header.fpas) and [seek positions](../../../../src/fpas/std/audio/flac/seek.fpas)
- [Bit input](../../../../src/fpas/std/audio/flac/bits.fpas), [prediction](../../../../src/fpas/std/audio/flac/prediction.fpas) and [channel reconstruction](../../../../src/fpas/std/audio/flac/frames.fpas)
- [Stream reads](../../../../src/fpas/std/audio/flac/reader.fpas) and [PCM checksum](../../../../src/fpas/std/audio/flac/checksum.fpas)
