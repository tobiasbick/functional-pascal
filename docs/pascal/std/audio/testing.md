# Verify audio

Run these checks from the repository root with a [published SDK](../../program-structure/build/bootstrap.md).
Use `bin/fpas.exe` on Windows. The default checks need no audio endpoint.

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
| [Voice limits](../../../../tests/fpas/std/audio/voices.fpas) | Slot reuse, stale IDs, clip seeks, command rollback, 64 voices, report capacity and stable order |
| [PCM feeds](../../../../tests/fpas/std/audio/feeds.fpas) | Initial prefill, full and closed feeds, missing interpolation neighbors, stopping during starvation and stereo interpolation across page boundaries after unaligned writes |
| [MP3 decoding](mp3.md#tests) | Independent PCM references, compressed frame boundaries, byte splits, seeks, trimming, loops and decoder errors |
| [FLAC decoding](flac.md#tests) | Signed samples, prediction, checksums, short reads, seeks, loops and playback failures |
| [WAV decoding](../../../../tests/fpas/std/audio/wav.fpas) | Sample extrema, every byte split, chunk bounds, invalid floats, seeks, file closure and truncation |
| [Simulated output](../../../../tests/fpas/std/audio/session.fpas) | Exact offline agreement, command order, slot reuse, simultaneous completions and 256 voices |
| [Measurements](../../../../tests/fpas/std/audio/measurements.fpas) | Interval boundaries, short blocks, command counts, unchanged events and the 512-sample limit |
| [File streaming](../../../../tests/fpas/std/audio/streaming.fpas) | Concurrent effects and streams, loop wraps, seeks, late reads, cancellation, limits and file errors |
| [Queue limits](../../../../tests/fpas/std/audio/queues.fpas) | Repeated reuse, stale controls, full queues, reservation rollback and terminal events after closure |
| [Atomic reservations](../../../../tests/fpas/std/audio/reservations.fpas) | Refill exactly one command position after each of 64 rejections, disable streaming and drain rejections after close |
| [Session lifetime](../../../../tests/fpas/std/audio/lifetime.fpas) | Idle wake, startup timeout, automatic release, session isolation and shutdown with paused, fading and queued voices |
| [Device sessions](../../../../tests/fpas/std/audio/device.fpas) | Invalid IDs, failed startup, clock selection and optional native playback |
| [Loopback recording](../../../../tests/fpas/std/audio/loopback.fpas) | Compare a float recording of the playback example with the offline reference |
| [SDK contracts](../../../../tests/native/audio/contracts.fpas) | Private unit rejection, separation of clip voices and feeds, required session ownership and SDK help |
| [SDK examples](../../../../tests/native/audio/examples.fpas) | Run five examples in a separate directory. Compare stereo PCM and check that a missing endpoint fails. |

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

For [MP3](mp3.md#tests), read a 48 kHz mono file one byte at a time.
Compare reads on both sides of the compressed frame and sparse index boundaries with a complete decode.
Check the 24 kHz stereo reference separately. Both channels have distinct sample values.

## Check the output thread

Use a [simulated device](session.md) to compare blocks without wall-clock timing.
Send each command before the corresponding `Advance` call. Compare samples, counts, positions and terminal boundaries with the offline mixer.
The SDK test plays [Harbor Chimes](examples.md#create-a-stereo-file) as a clip and as a file stream.
It cycles through requests of 1 to 512 frames. Both runs must reproduce all 768000 source samples in order.
Check any missing output frames for silence and include them in the final output clock.

To check pressure, use one command slot and leave a rejection unread.
Require `Full` for an additional command. Request a block and close with all event positions reserved.
Collect the remaining events after closure. Each admitted voice must have one terminal report.
With a thread limit of one, open a second session. Expect `StartupTimeout` and verify that the first session still works.

## Check file streams

Start [music and effects](examples.md#stream-music-with-effects) on separate buses.
Check a short file at a different sample rate. Pause and resume the music and compare both output channels.
Seek twice across a short loop. Check the first new sample, then remove the loop and drain the file.
Start two file streams, fade one and reuse its slot. Send a command to the old ID and check the rejection.

Fail a read after prefill and check that `Failed` releases the report reservation.
Place a nonfinite sample directly beyond the 8192-frame buffer of a paused stream.
Keep a second decoder queued at the thread limit until its opening deadline.
Close the first stream with the full buffer. Check that the first decoder never reads the invalid sample.

## Force output faults

The [native test](../../../../tests/native/audio/faults.fpas) copies the published standard library to a temporary directory.
It substitutes a [scripted endpoint](../../../../tests/native/fixtures/std/audio/device/scripted.fpas) for the OS driver in that copy.
The [test program](../../../../tests/native/audio/faultprobe.fpas) runs the normal output worker and uses the OS control signal.
It needs no audio hardware.
It checks the mixer deadline with fixed durations for full and short blocks.

- Accept 3, 0, 2 and 3 frames from one eight-frame block. Compare all 16 samples and the completion with the offline mixer.
- Report one underrun on the blocked write. Require one mixer call and one underrun in the interval.
- Remove the endpoint or time out the device wait. Expect one `OutputFailed` and one `Failed` at the same mixer boundary.
  Reject subsequent commands and measurements.
- Stop a looping voice during a partial write and close immediately. Require one `Stopped` report.

## Check native output

Use the [silent probe](examples.md#play-on-a-device) to check one [device](device.md).
The probe leaves the system volume unchanged. A missing endpoint gives `NoOutput`.

For the optional test, set `FPAS_TEST_AUDIO` to `yes` in the process that runs the audio tests.
The test needs an available playback endpoint. It sets the voice gain to zero.
The [MP3 output check](../../../../tests/fpas/std/audio/mp3/device.fpas) must drain all 3456 source frames without starvation.
The [FLAC output check](../../../../tests/fpas/std/audio/flac/playback.fpas) checks the same frame count with a muted 48 kHz stream.
On Linux, set `FPAS_TEST_AUDIO_CLIENT` to `pulse` or `pipewire` to require a specific client.
Check that an invalid ID for either client returns `NoOutput` even with a working default.

To check a Linux host without an audio server, set `FPAS_TEST_AUDIO` to `none`.
Expect an empty list and `NoOutput` for native playback. Verify that simulated output still advances.

```sh
bin/fpas test --filter Tests.Fpas.Std.Audio.Device tests/fpas/std/audio-tests.fpasproj
```

Play three single-frame clips in sequence. Drain each clip and check the next start position and the underrun count.
Check pause, resume, a short wait that expires, normal completion and cancellation during a loop.
Reopen the same ID eight times. During each idle interval, expect zero mixer calls, no old events and rejection of the old voice ID.
Start a muted loop, request a fade and close during playback. Collect one terminal event per loop.

Reserve only one child and start a file stream.
The decoder must miss its opening deadline. Expect `WaitIdle` to finish and `Poll` to report `StartupTimeout`.

### Check the stream rate on WSLg

Use the WSLg session with its existing PulseAudio connection. Run the [muted playback benchmark](benchmark.md#run-on-the-default-device) with `--device`.
While it runs, use a second terminal in the same distribution. If `pactl` is available, run these commands.

```sh
pactl list sink-inputs
pactl list short sinks
```

Find the input with `application.name = "FPAS"`. Check for `float32le 2ch 48000Hz` and note the sink number.
Match that number in the second list. Record the sink rate separately. The server can resample the stream.

For native PipeWire, check the `pipewire:` endpoint in the benchmark output.
Use `pw-top` to read the stream format, graph rate and error count while playback runs.
A `pulse:` endpoint on a PipeWire server exercises the PulseAudio client.

### Device results

| System | Check | Result |
| --- | --- | --- |
| Windows x86-64 | Open four active WASAPI endpoints by ID and send silence. | All four drained. The shared mixes used 48000 Hz with two or eight channels. The default client buffer held 1056 frames. |
| Windows x86-64 | Stream the 384000-frame WAV at double speed with an overlapping effect at zero gain. | Both voices completed. Pause, resume, stop and reopening also passed. |
| Linux x86-64 in WSLg | Select the default PulseAudio sink. Send silence and check the server format. | The client sent 48000 Hz stereo float samples. The RDP sink ran at 44100 Hz. |
| Linux x86-64 in WSL | Open a virtual stereo sink through native PipeWire and through `pipewire-pulse`. | Both clients drained and restarted three one-frame clips. Both reopened the selected ID and cancelled a loop. |
| Linux x86-64 in WSL | Offer both services, then remove the only native sink before opening a new session. | Automatic selection changed from PipeWire to PulseAudio. The explicit PipeWire ID returned `NoOutput`. |
| Linux x86-64 in WSL | Stop each isolated server during playback. | Both clients reported `DeviceLost`. Removing the selected PipeWire sink also reported `DeviceLost`. A new session opened the remaining sink. |
| Linux x86-64 in WSL | Make both services unavailable. | The list was empty. Opening returned `NoOutput`. Simulated output still advanced. |

### Compare a virtual sink

Use an isolated virtual sink at 48000 Hz with no other streams. Keep the sink volume at unity.
Record only its monitor in a stereo `float32` WAV file. Include silence before and after the tone.
Run the [playback example](examples.md#play-on-a-device) with `--tone` and the explicit virtual sink ID.
Use a separate recording for each client.

Set `FPAS_TEST_AUDIO_LOOPBACK` to the absolute path of the recording.
Run `bin/fpas test --filter Tests.Fpas.Std.Audio.Loopback tests/fpas/std/audio-tests.fpasproj`.
The test aligns the first signal on a frame boundary. It compares all 28800 samples and checks the trailing silence.
This comparison requires a lossless path without volume changes or rate conversion.
It does not measure speaker output or end-to-end latency.

## Measure separately

Use the [release benchmarks](benchmark.md) for block timing, aliasing and sustained playback.
Offline tests do not establish device latency, driver support or sustained real-time playback.
