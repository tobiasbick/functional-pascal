# Measure sprite submission

Use the [benchmark project](../../../../benchmarks/graphics/sprites.fpasproj) on a desktop with Vulkan.
Build once with optimization. Start a fresh process for each row so that a previous run cannot raise the memory peak.
On Windows use `bin/fpas.exe` and add `.exe` to the executable name.

```sh
bin/fpas build --release benchmarks/graphics/sprites.fpasproj .temp-data/sprites
.temp-data/sprites 1
.temp-data/sprites 1000
.temp-data/sprites 10000
.temp-data/sprites 1 --alternating
.temp-data/sprites 1000 --alternating
.temp-data/sprites 10000 --alternating
.temp-data/sprites 10000 --reference
```

On Linux add `--wayland` or `--x11` to select the desktop.
Keep the entire 400 × 400 grid visible. Use the same driver, display and power settings for comparisons.

## Workload

Upload two 2 × 1 atlases before timing and prepare an immutable list of 4 × 4 sprites.
The normal sequence uses one atlas. `--alternating` switches textures at each sprite.
Both sequences vary the source rectangle. Set `MaxCommands` to the selected count.
The [indexed path](vulkan/batches.md) uses the default capacity of 16384.
`--reference` selects one triangle strip per sprite.

Use FIFO presentation. Discard eight warm-up presentations. Measure 61 presented frames.
The program verifies each draw count and the visible instance count.
It rejects unexpected uploads during measurement and a geometry buffer smaller than the requested size.
The [acceptance results](../../../future/game/graphics.md#sprite-measurements) include the reference run.

## Read the output

| Field | Measurement |
| --- | --- |
| `sprites`, `draws` | Visible instances and verified GPU draw calls per frame |
| `geometry` | Bytes of instance data per frame. Each sprite uses 64 bytes and two triangles. |
| `buffer` | Device allocation in bytes for the shared index and instance data, including padding |
| `thread_ns` | Mean CPU time of the calling thread per presented frame, in nanoseconds |
| `work_ns` | Median elapsed time in `G.Draw` after subtracting the recorded wait intervals, in nanoseconds |
| `wait_ns` | Median elapsed time in [acquisition, fence waits and queue presentation](vulkan/submission.md), in nanoseconds |
| `peak` | Process peak resident bytes, including the runtime and driver |

Add the draw and wait intervals of deferred attempts to the next presented frame.
Compute the two medians independently. They do not measure GPU execution or the time until a frame becomes visible.
The thread time includes event processing, record and submit work, and CPU activity inside the driver calls.
It excludes driver worker threads. A coarse CPU clock can give the same reading on several successive frames.

Windows uses [thread times](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getthreadtimes)
and the [peak working set](https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-process_memory_counters).
Linux uses [`getrusage`](https://man7.org/linux/man-pages/man2/getrusage.2.html) for the current thread and process.
Report the geometry allocation separately. The process peak cannot identify all device-local allocations.

## Source

- [Sprite lists, presentation and samples](../../../../benchmarks/graphics/sprites.fpas)
- [CPU and resident memory measurements](../../../../benchmarks/graphics/metrics.fpas)
