# Audio examples

Use these console programs with the installed FPAS SDK.
Only `play.fpas` needs a playback endpoint to send samples to a device.
Copy [chimes.fpas](../../../../examples/std/audio/chimes.fpas),
[stream.fpas](../../../../examples/std/audio/stream.fpas), [session.fpas](../../../../examples/std/audio/session.fpas),
[music.fpas](../../../../examples/std/audio/music.fpas) and [play.fpas](../../../../examples/std/audio/play.fpas) into an empty directory.
Put `fpas` on the search path.

## Create a stereo file

```sh
fpas run chimes.fpas -- chimes.wav
```

Choose a new file name. The program refuses to overwrite an existing file.
It reports 384000 stereo frames and 1536044 bytes. Use [play.fpas](#play-on-a-device) to hear the result.

The program synthesizes one bell at 32000 Hz and stores it in a small mono WAV in memory.
[Decode](wav.md) it once. Start the same clip at different rates and positions in the stereo field.
A second strike on the next beat adds a quieter echo. A sine on the music bus supplies the bass.
The last three beats fade the master gain to silence.

The example packs the result as 16-bit stereo PCM at 48000 Hz.
The small writer belongs to the example. `Std.Audio` returns interleaved floating-point samples.

## Inspect an audio file

```sh
fpas run stream.fpas -- chimes.wav
```

The program reads up to 1024 input frames at a time.
It keeps the [feed](mixer.md#supply-a-feed) ready before each 256-frame render.
The final report uses the completion boundary to exclude padding in the last output block.
For `chimes.wav` expect 384000 input and output frames, a peak near 0.53 and zero clipped samples.

Use any [supported WAV file](wav.md#accepted-profile), [MP3 file](mp3.md) or [FLAC file](flac.md) as input.
The source and output frame counts differ when the source has a different sample rate.

## Simulate stereo output

```sh
fpas run session.fpas
```

The [session](session.md) starts two voices on the same 384-frame tone.
It pans one voice to each side. The right voice pauses for the first 128 output frames.
The program requests blocks of 128, 256 and 128 frames. It closes the session and prints the queued events.

```text
Started at frame 0
Started at frame 0
Left ended at frame 384
Right ended at frame 512
Simulated stereo output · 512 frames · clipped 0
2 voices ended
```

## Stream music with effects

Use the file from [Create a stereo file](#create-a-stereo-file).

```sh
fpas run music.fpas -- chimes.wav
```

The [session](session.md#stream-an-audio-file) reads the file in the background.
It waits for `Started` before the first block and plays the same short tone at two rates, one per side.
The effects end at output frames 3200 and 4800. The music uses all 384000 source frames.
The program reports three completed voices and the number of missing frames.
This count can vary because the simulation can request blocks faster than the decoder can read.

You can also pass your own `music.mp3` or `music.flac` to `music.fpas` and `play.fpas`.
The decoder detects the file format from the data. The reported duration depends on the track.

## Play on a device

Run these commands to list the [playback endpoints](device.md#select-an-output) and send silence to the default device.

```sh
fpas run play.fpas -- --list
fpas run play.fpas -- --probe
```

An asterisk marks the default candidate. The next line gives the ID.
The probe reports the selected ID, sample rate, channel count, period and buffer size.
On Linux, `pipewire:` identifies a native stream. The `pulse:` prefix identifies a PulseAudio connection, including `pipewire-pulse`.
The server can use a different rate for its output.
On success it prints `Drained 14400 source frames`. If no endpoint is available, expect `NoOutput`.

The following commands produce sound. Set a comfortable playback level first.

```sh
fpas run play.fpas -- --tone
fpas run play.fpas -- chimes.wav
fpas run play.fpas -- music.mp3
```

The first command plays a 440 Hz tone for 0.3 seconds.
The second command streams the file from [Create a stereo file](#create-a-stereo-file).
It prints `Drained 384000 source frames` when playback finishes.
The third command plays your MP3 file and reports its decoded frame count.
For a specific device, append the quoted ID after `--probe`, `--tone` or the file name.

## Run from the checkout

Use a fresh output name under `.temp-data/`. On Windows use `bin/fpas.exe`.

```sh
bin/fpas run examples/std/audio/chimes.fpas -- .temp-data/chimes.wav
bin/fpas run examples/std/audio/stream.fpas -- .temp-data/chimes.wav
bin/fpas run examples/std/audio/session.fpas
bin/fpas run examples/std/audio/music.fpas -- .temp-data/chimes.wav
bin/fpas run examples/std/audio/play.fpas -- --list
bin/fpas run examples/std/audio/play.fpas -- --probe
```
