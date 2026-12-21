# Measure the offline mixer

Build the [mixer benchmark](../../../../benchmarks/audio/mixer.fpas) from its
[project](../../../../benchmarks/audio/mixer.fpasproj) with optimizations enabled.
Run it on an idle host. Use `bin/fpas.exe` and add `.exe` to the output path on Windows.

```sh
bin/fpas build --release benchmarks/audio/mixer.fpasproj .temp-data/mix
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
`over` counts blocks taking more than 5333333 ns, the duration of one block rounded down.
This count measures offline work. Device underruns require a separate playback test.

See the [recorded measurements](../../../future/game/audio/README.md#offline-measurements).
