# Measure audio performance

## Run the offline mixer

Build the [mixer benchmark](../../../../benchmarks/std/audio/mixer.fpas) from its
[project](../../../../benchmarks/std/audio/mixer.fpasproj) with optimizations enabled.
Run it on an idle host. Use `bin/fpas.exe` and add `.exe` to the output path on Windows.

```sh
bin/fpas build --release benchmarks/std/audio/mixer.fpasproj .temp-data/mix
.temp-data/mix
```

## Measure conversion artifacts

Construct a unit sine at the source rate. Render one tenth of a second as 20 blocks of 240 stereo frames.
Measure the left channel at a single frequency with sine and cosine projections.
Scale the magnitude by two divided by 4800. A unit sinusoid at that frequency gives an amplitude of 1.

| Input | Output bin | Purpose |
| --- | --- | --- |
| 12000 Hz at 44100 frames per second | 12000 Hz | Measure the retained signal. |
| 12000 Hz at 44100 frames per second | 15900 Hz | Measure the folded image of the input tone after linear interpolation. |
| 30000 Hz at 96000 frames per second | 18000 Hz | Measure aliasing when the conversion drops every second sample. |

Use the same inputs to compare future filters. Check both the amplitude of the wanted tone and the suppression of the image.

## Measure integer input and saturation

Run `.temp-data/mix --pcm` to time only the three conversion cases.
The `pcm16=4096` row times `Clip.Decode` with an in-memory mono WAV at 48000 Hz.
Each group of four signed 16-bit samples decodes to -1, 0.25, 0.75 and -0.25.
The benchmark checks the sample count and the last group outside the timed interval.

The next two rows use the same clip and time `Render` for 256 stereo frames.
At gain 1 the mixer clips no samples. At gain 2 it clips 256 samples per block.
The benchmark checks both channels, the clipping count and starvation after each call.
All three rows use the same warmup and trial counts as the other mixer cases.
See the [comparison of PCM decoders and limiters](../../program-structure/compiler/fpasm-benchmarks.md#pcm-conversion-and-clipping).

## Measure block time

Run 16 warm-up blocks and 301 measured blocks for each row.
Time `Render` with the [monotonic clock](../time.md). Exclude source generation and feed refills.
Each block contains 256 output frames at 48000 Hz.

1. Mix one looping mono effect at 44100 Hz.
2. Mix 32 overlapping effects with two stereo PCM feeds at the output rate.
3. Mix 64 effects without feeds.

The effects use 16 playback speeds. The program checks the active count, starvation and clipping for each block.
It sums the left samples at frame 10 across measured blocks for a repeatability check.
Compare `median_ns`, `p99_ns` and `max_ns` in nanoseconds.
`over` counts calls taking more than 5333333 ns, the duration of one render block rounded down.
The duration of a render block is not a deadline for decoding an entire WAV.
This count measures offline work. Device underruns require a separate playback test.

## Measure playback

Generate the [stereo WAV](examples.md#create-a-stereo-file) and build the [playback benchmark](../../../../benchmarks/std/audio/playback.fpas)
from its [project](../../../../benchmarks/std/audio/playback.fpasproj). Use the same input on each host.

```sh
bin/fpas run examples/std/audio/chimes.fpas -- .temp-data/chimes.wav
bin/fpas build --release benchmarks/std/audio/playback.fpasproj .temp-data/playback
.temp-data/playback .temp-data/chimes.wav
```

The benchmark loops 32 mono effects at 16 playback speeds and opens the file twice on separate decoder threads.
It waits for all 34 voices to start. It sets the master gain to zero before playback and leaves the system volume unchanged.

The default run uses a [simulated session](session.md). It requests 16 warm-up blocks, then 301 blocks of 256 frames.
Before each request it queues a gain change on the effects bus.
`advance` measures the time from the call to `Advance` until the block reaches the caller.
`mix` measures the time inside the mixer on the output thread. Both use a monotonic clock.

### Run on the default device

Run one of these commands only when a [playback endpoint](device.md) is available.

```sh
.temp-data/playback .temp-data/chimes.wav --device
.temp-data/playback .temp-data/chimes.wav --steady
```

Both commands allow five seconds for warmup. `--device` measures ten seconds. `--steady` measures ten minutes.
The caller changes the effects gain ten times per second and reads [`Measure()`](session.md#measure-a-session) once a second.
The device sets the pace. Record `endpoint` with each run to identify the selected client and device.
Compare `period` and `buffer` with the mixer limit `block` in frames.

| Output | How to read it |
| --- | --- |
| `mix` | Median, 99th percentile and maximum duration of full blocks in nanoseconds. The row appears only if a full block ran. |
| `late` | Mixer calls that exceeded the duration of their own block. A full block lasts about 5.33 ms. |
| `starved` | Missing stream frames. An input delay can affect one voice while device playback continues. |
| `underruns` | Empty Windows queues, PulseAudio underflows or estimated PipeWire underruns. See [device counters](device.md#select-an-output). |
| `command_ns` | Total worker time for `commands` gain changes, excluding time in the queue |
| `wall_ns` and `cpu_ns` | Elapsed time and total process CPU time during the measured interval |
| `peak_resident_bytes` | Highest resident size of the process through the end of the interval, including startup |

### Check allocation separately

Collect allocation and [heap](../../program-structure/compiler/native-heap.md) data in a separate run.
Use `--sample` for the longer device run. The profile includes startup and shutdown.
Keep the unprofiled run for timing comparisons.

```sh
bin/fpas profile run --output .temp-data/audio.json benchmarks/std/audio/playback.fpasproj -- .temp-data/chimes.wav
bin/fpas profile run --sample --output .temp-data/device.json benchmarks/std/audio/playback.fpasproj -- .temp-data/chimes.wav --device
```

Compare playback results on the same host and device.
