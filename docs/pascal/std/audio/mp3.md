# Decode MP3 audio

Use [`Std.Audio`](../audio.md) for MPEG-1 and MPEG-2 Layer III files.
The decoder runs in FPAS on Windows and Linux. It selects the format from the data.
Use the same operations for [WAV](wav.md).

## Choose a playback method

- For a short effect, call `Clip.Load(Path, Limits())` or `Clip.Decode(Data, Limits())`.
  Play the returned clip as often as needed. The default 16 MiB limit applies to decoded samples.
  Each frame needs four bytes per channel. A failed operation returns no partial clip.
- For music, call `Audio.PlayStream(Path, A.Playback(Group := A.Bus.Music))` in a [session](session.md#stream-an-audio-file).
  The decoder thread keeps the compressed input, overlap and filter history between requests.
  Keep the file unchanged until playback ends.
- For direct access, call `Stream.FromFile(Input)` or `Stream.Open(Size, ReadAt)`.
  Follow the [reader lifetime and range rules](wav.md#read-by-frame).
  Use `SourceFormat()` and `Frames()` for the decoded layout and length.
  Each `Read(First, Count)` restores its own history. Read 1 through 8192 frames at a time.
  A read at the end returns an empty clip.

Try the [music and playback examples](examples.md#stream-music-with-effects) with your own MP3 file.

## Accepted profile

| Input | Supported values |
| --- | --- |
| MPEG-1 Layer III | 32000, 44100 or 48000 Hz, indexed bit rates from 32 to 320 kbit/s, 1152 frames per channel |
| MPEG-2 Layer III | 16000, 22050 or 24000 Hz, indexed bit rates from 8 to 160 kbit/s, 576 frames per channel |
| Channels | Mono, stereo, dual channel and joint stereo with mid/side or intensity coding |
| Frames | Fixed or variable bit rates, optional padding and protected audio frames |
| Tags | Leading ID3v2.2 through ID3v2.4, one trailing ID3v1 tag and an optional first Xing or Info frame |

Keep the rate and channel count constant. Supply a complete seekable file.
The decoder skips tag contents. It does not search arbitrary bytes for a sync word.
Other layers, MPEG-2.5, free format and changes in layout return `Unsupported`.

## Seek and loop

A source frame contains one sample per channel. All positions count source frames at the original rate.
The decoder excludes the Xing or Info frame and checks its declared frame count when present.
It uses delay and padding from recognized LAME, Lavc and Lavf fields.
An accepted delay is at most 3000 samples. Padding must be 529 through 3000 samples.
The decoder adds 529 samples to the leading skip and subtracts 529 from the trailing cut.
It applies these offsets once, before interpreting seeks and [loop bounds](mixer.md).

Without usable trim data, the source includes the encoder delay and padding.
Choose loop points from the decoded audio. A loop over the entire file can include silence.

Opening scans compressed frame boundaries once. The index stores two 64-bit offsets every 32 frames.
A seek reads earlier payload bytes to refill the bit reservoir and decodes up to 1152 earlier source frames
to restore the transform overlap and synthesis filter. It discards these samples before returning the requested range.

## Limits and errors

A stream keeps at most 65536 bytes of input lookahead, 511 bytes of reservoir history for MPEG-1
or 255 for MPEG-2, and one decoded compressed frame per cursor.
The transform tables, channel history, temporary arrays and [session queue](session.md#stream-an-audio-file) use separate storage.

| Error | Cause |
| --- | --- |
| `UnknownFormat` | No recognizable signature at the start or after the leading tags |
| `Truncated` | Missing header or frame bytes, a short tag or fewer frames than declared |
| `InvalidData` | Reserved header fields, incorrect protected audio CRC, inconsistent metadata, unavailable reservoir data or invalid coding fields |
| `LimitExceeded` | More than 4294967303 file bytes, more than eight leading tags, more than 16 MiB of leading metadata, more than 65536 index entries or a clip over budget |
| `Io(Cause)` | An input operation failed |

Opening checks frame boundaries. A later read can still fail when it decodes the payload.
A [failed voice](session.md) reports its error independently of other voices.

## Tests

Run `bin/fpas test --filter Tests.Fpas.Std.Audio.Mp3 tests/fpas/std/audio-tests.fpasproj`.
See the [reference files and measurements](../../../future/game/audio/mp3.md) for the numerical checks.

- [Mono test signal and split reader](../../../../tests/fpas/std/audio/mp3/signal.fpas)
- [PCM, seeking and gapless metadata](../../../../tests/fpas/std/audio/mp3/samples.fpas)
- [MPEG-2 stereo reference](../../../../tests/fpas/std/audio/mp3/lowrate.fpas)
- [Headers, CRC and bit limits](../../../../tests/fpas/std/audio/mp3/validation.fpas)
- [Looping, seeking, closure and independent voice failure](../../../../tests/fpas/std/audio/mp3/playback.fpas)
- [Optional device playback](../../../../tests/fpas/std/audio/mp3/device.fpas)

## Source

- [Frame headers, CRC and bounded reads](../../../../src/fpas/std/audio/mp3/frames.fpas)
- [Metadata and sparse index](../../../../src/fpas/std/audio/mp3/index.fpas)
- [Reservoir and seek history](../../../../src/fpas/std/audio/mp3/reader.fpas)
- [Bounded bit reader](../../../../src/fpas/std/audio/mp3/bits.fpas)
- [Granule and channel parameters](../../../../src/fpas/std/audio/mp3/side.fpas)
- [Scale factor bands](../../../../src/fpas/std/audio/mp3/bands.fpas)
- [Scale factors and gains](../../../../src/fpas/std/audio/mp3/scales.fpas)
- [Huffman trees](../../../../src/fpas/std/audio/mp3/books.fpas)
- [Entropy decoding and requantization](../../../../src/fpas/std/audio/mp3/huffman.fpas)
- [Channel reconstruction](../../../../src/fpas/std/audio/mp3/stereo.fpas)
- [Reordering, alias reduction and inverse transforms](../../../../src/fpas/std/audio/mp3/hybrid.fpas)
- [Polyphase synthesis](../../../../src/fpas/std/audio/mp3/synthesis.fpas)
- [Frame decoding](../../../../src/fpas/std/audio/mp3/decode.fpas)
