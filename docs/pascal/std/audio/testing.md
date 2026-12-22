# Verify audio without a device

Run these checks from the repository root with a [published SDK](../../program-structure/bootstrap.md).
Use `bin/fpas.exe` on Windows. The tests need no audio endpoint.

```sh
bin/fpas test tests/fpas/std/audio-tests.fpasproj
bin/fpas test --release tests/fpas/std/audio-tests.fpasproj
bin/fpas test --filter Tests.Native.Audio tests/native/native-tests.fpasproj
```

## Compare the samples

| Test source | Checks |
| --- | --- |
| [Mixing](../../../../tests/fpas/std/audio/mixing.fpas) | Silence, final block length, immutable clips, off-center impulses, opposite channels, tone overlap, gain ramps and clipping |
| [Resampling](../../../../tests/fpas/std/audio/resampling.fpas) | Linear interpolation, exact rate conversion, repeated wraps, fractional positions and independence from block size |
| [Voice limits](../../../../tests/fpas/std/audio/voices.fpas) | Slot reuse, foreign and stale IDs, command rollback, 64 active voices, report capacity and stable order |
| [PCM feeds](../../../../tests/fpas/std/audio/feeds.fpas) | Initial prefill, full and closed feeds, missing interpolation neighbors, stopping during starvation and streamed stereo equivalence |
| [WAV decoding](../../../../tests/fpas/std/audio/wav.fpas) | Sample extrema, every byte split, chunk bounds, invalid floats, seeks, file closure and truncation |
| [Simulated output](../../../../tests/fpas/std/audio/session.fpas) | Exact offline agreement, command order, slot reuse, simultaneous completions and 256 voices |
| [Queue limits](../../../../tests/fpas/std/audio/queues.fpas) | Repeated reuse, stale controls, full queues, reservation rollback and terminal events after closure |
| [Session lifetime](../../../../tests/fpas/std/audio/lifetime.fpas) | Idle wake, startup timeout, automatic release, session isolation and shutdown with paused, fading and queued voices |
| [SDK contracts](../../../../tests/native/audio/contracts.fpas) | Private unit rejection, separation of clip voices and feeds, required session ownership and SDK help |
| [SDK examples](../../../../tests/native/audio/examples.fpas) | Copy the three example programs, generate a file, check its PCM through a session and read it as a stream |

The block comparison renders the same 1901 output frames with capacities 1, 3, 7, 63, 255, 256, 1024 and 4096.
Require exact equality of the samples, clipped counts, positions and completion boundaries.
For a 44100 Hz source at normal speed, check every 160 output frames against 147 source frames.
Use an absolute tolerance of 0.000001 for the two synthesized sine waves.

## Check bounded reading

Split a short stereo WAV at every byte offset and repeat with a one-byte reader.
Compare complete decoding with positional reads in reverse order.
Use a synthetic reader near the RIFF size limit and request the last frame.
Fail a complete load on its budget before requesting any samples.
Repeat a file read across a 65536-byte boundary and check that the original file position stays unchanged.
Place a nonfinite float in the next block. Check that the complete load fails and earlier frames still decode.
Check both sides of the 65536-chunk limit, including empty chunks.

## Check the output thread

Use a [simulated device](session.md) to compare blocks without wall-clock timing.
Send each command before the corresponding `Advance` call. Compare samples, counts, positions and terminal boundaries with the offline mixer.
The SDK test decodes [Harbor Chimes](examples.md#create-a-stereo-file) and submits the clip to a session.
It cycles through requests of 1 to 512 frames. It compares all 768000 returned channel samples with the source.

To check pressure, use one command slot and leave a rejection unread.
Require `Full` for an additional command. Request a block and close with all event positions reserved.
Collect the remaining events after closure. Each admitted voice must have one terminal report.
With a thread limit of one, open a second session. Expect `StartupTimeout` and verify that the first session still works.

## Measure separately

Use the [release benchmark](benchmark.md) for block timing and aliasing.
Offline tests do not establish device latency, driver support or sustained real-time playback.
