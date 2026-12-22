# Audio examples

Use these console programs with the installed FPAS SDK.
They work without speakers, a window or an audio service.
Copy [chimes.fpas](../../../../examples/std/audio/chimes.fpas),
[stream.fpas](../../../../examples/std/audio/stream.fpas) and [session.fpas](../../../../examples/std/audio/session.fpas) into an empty directory.
Put `fpas` on the search path.

## Create a stereo file

```sh
fpas run chimes.fpas -- chimes.wav
```

Choose a new file name. The program refuses to overwrite an existing file.
It reports 384000 stereo frames and 1536044 bytes. Open the file in an audio player to hear the result.

The program synthesizes one bell at 32000 Hz and stores it in a small mono WAV in memory.
[Decode](wav.md) it once. Start the same clip at different rates and positions in the stereo field.
A second strike on the next beat adds a quieter echo. A sine on the music bus supplies the bass.
The last three beats fade the master gain to silence.

The example packs the result as 16-bit stereo PCM at 48000 Hz.
The small writer belongs to the example. `Std.Audio` returns interleaved floating-point samples.

## Inspect a WAV file

```sh
fpas run stream.fpas -- chimes.wav
```

The program reads up to 1024 input frames at a time.
It keeps the [feed](mixer.md#supply-a-feed) ready before each 256-frame render.
The final report uses the completion boundary to exclude padding in the last output block.
For `chimes.wav` expect 384000 input and output frames, a peak near 0.53 and zero clipped samples.

Use any [supported WAV file](wav.md#accepted-profile) as input.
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

## Run from the checkout

Use a fresh output name under `.temp-data/`. On Windows use `bin/fpas.exe`.

```sh
bin/fpas run examples/std/audio/chimes.fpas -- .temp-data/chimes.wav
bin/fpas run examples/std/audio/stream.fpas -- .temp-data/chimes.wav
bin/fpas run examples/std/audio/session.fpas
```
