# `Std.Audio`

Mix tones, PCM samples, [WAV files](audio/wav.md), [MP3 files](audio/mp3.md) and [FLAC files](audio/flac.md) into stereo blocks.
One output frame contains a left sample followed by a right sample. Both are `float32`.
The output rate `MixRate` is 48000 frames per second.

Use `Render` to advance an [offline mixer](audio/mixer.md) on the calling thread.
Use [`Session.Open`](audio/device.md) for native playback on Windows and Linux.
Windows uses WASAPI. [Linux](audio/device.md#linux) prefers native PipeWire and falls back to PulseAudio, including WSLg.
Use [`Session.OpenSimulated`](audio/session.md) to request blocks on a separate thread without an audio device.
Both sessions use `Play` for clips and [`PlayStream`](audio/session.md#stream-an-audio-file) for WAV, MP3 and FLAC files.
Each file has its own decoder thread.
Call [`Session.Measure`](audio/session.md#measure-a-session) to check mixing times, stream starvation and device underruns.
Try the [silent probe](audio/examples.md#play-on-a-device) or create and play [Harbor Chimes](audio/examples.md).

## Mix two voices

Save this program as `mix.fpas`. Run `fpas run mix.fpas` with the installed SDK.
Each call to `Play` starts a new cursor on the same mono clip.
The second voice starts 240 output frames after the first.

```pascal run
program MixTwoClips;

uses Std.Audio as A;
uses Std.Console as Console;

begin
  var Mix: A.Mixer := A.Mixer.Create(A.Options()).Unwrap();
  const Bell: A.Clip := A.Clip.Tone(440.0, 480).Unwrap();
  discard A.Play(var Mix, Bell, A.Playback(Gain := 0.25, Pan := -1.0)).Unwrap();
  discard A.Render(var Mix, 240).Unwrap();
  discard A.Play(var Mix, Bell, A.Playback(Gain := 0.25, Pan := 1.0)).Unwrap();
  const Overlap: A.Block := A.Render(var Mix, 240).Unwrap();
  Console.WriteLn($"Frames {Overlap.Frames()} samples {Overlap.Samples.Length()}");
  Console.WriteLn($"First voice ended at {A.Poll(var Mix).Unwrap().OutputFrame}");
end;

end program;

```

```text stdout
Frames 240 samples 480
First voice ended at 480
```

Use `Unwrap` for known inputs in small examples. Handle `Error(Problem)` for user input, file operations and exhausted capacities.

## Choose a source

| Call | Result |
| --- | --- |
| `Clip.Tone(Hertz, Frames)` | A mono sine at the mix rate, with unit amplitude and zero initial phase |
| `Clip.FromPcm(Layout, Data)` | A clip from complete interleaved frames at the specified rate |
| `Clip.Decode(Data, Limits())` | A complete WAV, MP3 or FLAC clip from an encoded byte array |
| `Clip.Load(Path, Limits())` | A complete WAV, MP3 or FLAC clip from a regular file |
| `Stream.FromFile(Input)` | A seekable decoder that borrows a file opened with [`File.OpenRead`](io/fs/file.md) |
| `Stream.Open(Size, ReadAt)` | A seekable decoder over a stable source of `Size` bytes |

`Format` defaults to one channel and 48000 frames per second.
`Format.IsValid()` accepts one or two channels and integer rates from 1 to 384000.
Use `Channels := 2` for stereo. Supply complete pairs in left, right order.
`Clip.FromPcm` accepts nonempty arrays of finite `float32` samples up to 256 MiB.
`Clip.Tone` accepts a frequency above zero and below 24000 Hz. It generates 1 to 4194304 samples.

A `Clip` holds immutable PCM. Use `SourceFormat()`, `Frames()` and `Samples()` to inspect it.
Changing a copy of the input or output array leaves the clip unchanged.
A [stream read](audio/wav.md#read-by-frame) can return an empty clip at the end of the source.
For [MP3](audio/mp3.md#seek-and-loop), positions start after any recognized delay.
For [FLAC](audio/flac.md), frame zero is the first sample in each channel.
`Play` and `Push` require nonempty clips.

## Drive the mixer

1. Call `Mixer.Create(Options())`. Keep the result in a `var` binding.
2. Start a clip with `Play` or [supply blocks](audio/mixer.md#supply-a-feed) to a `Feed`.
3. Save the `Voice` ID for [control and inspection](audio/mixer.md#control-a-voice).
4. Call `Render(var Mix, Frames)` for each block. Request a shorter final block when necessary.
5. Collect [completion reports](audio/mixer.md#collect-completions) with `Poll(var Mix)` until it returns `None`.

`Block.Frames()` is the output frame count. `Samples.Length()` is twice this count.
Silence fills unused output. `Clipped` counts individual channel samples outside the output range before limiting.
`Starved` counts missing output frames across running feeds.
Check `Mix.Frames()` for total output time and `Mix.ActiveVoices()` for occupied slots.

## Further reading

- [Settings, controls and mixing rules](audio/mixer.md)
- [Session commands, events and simulated output](audio/session.md)
- [Device selection and native playback](audio/device.md)
- [WAV limits and errors](audio/wav.md)
- [MP3 decoding, seeking and trimming](audio/mp3.md)
- [FLAC decoding and integrity checks](audio/flac.md)
- [Tests and example checks](audio/testing.md)
- [Block timing and resampling measurements](audio/benchmark.md)

## Source

- [Public API and offline mixer](../../../src/fpas/std/audio.fpas)
- [Clip and stream operations](../../../src/fpas/std/audio/sources.fpas)
- [Bounded positional reads](../../../src/fpas/std/audio/encoded.fpas)
- [PCM format, limits and errors](../../../src/fpas/std/audio/pcm.fpas)
