# Native game development in FPAS

Build a small Vulkan window first. Use the same FPAS program on Windows and Linux.
Then use each new library in a runnable example before the game depends on it.
The [native window](../../pascal/std/ui/window.md) and [Vulkan presenter](../../pascal/std/graphics/vulkan.md) have a runnable example.
The [Linux VM checks](milestone-1/verification.md#linux-vm) cover window events, Vulkan presentation and resource use.
[`Std.Graphics`](../../pascal/std/graphics.md) and [`Std.Graphics.Png`](../../pascal/std/graphics/png.md)
implement steps 2.1 through 2.3.
[`Std.Audio`](../../pascal/std/audio.md) implements the offline mixer and WAV decoder in step 3.1.
Step 3.2 provides [simulated output](../../pascal/std/audio/session.md) with queued controls and background file decoding.
[Step 3.3](audio/README.md#33-write-to-a-device) provides [native playback](../../pascal/std/audio/device.md) on Windows and Linux.
[Step 3.4](audio/README.md#34-verify-playback) provides [playback measurements](audio/playback.md) and [fault tests](../../pascal/std/audio/testing.md#force-output-faults).
Steps [3.5](audio/README.md#35-add-pulseaudio) and [3.6](audio/README.md#36-add-native-pipewire) provide PulseAudio and native PipeWire.
Linux prefers PipeWire and uses PulseAudio as the fallback. [Step 3.7](audio/README.md#37-remove-direct-alsa-access) removes direct ALSA access.
The [Linux tests](audio/playback.md#linux-server-playback) verified 48000 Hz client streams on WSLg and two isolated PipeWire servers.

[`Std.Game`](../../pascal/std/game.md) provides fixed ticks, explicit turns and headless replay in [step 4.1](engine.md#41-tick-and-input).
[`Std.Game.Host`](../../pascal/std/game/host.md) and [`Std.Game.Desktop`](../../pascal/std/game/desktop.md)
connect the session to background work, graphics and sound in [step 4.2](engine.md#42-host-and-effects).
[`Std.Game.Scene2D`](../../pascal/std/game/scene2d.md), [`Std.Game.Camera2D`](../../pascal/std/game/camera2d.md)
and [`Std.Game.Animation`](../../pascal/std/game/animation.md) provide [step 4.3](engine.md#43-presentation).
[`Std.Game.Tilemap`](../../pascal/std/game/tilemap.md) provides [step 4.4](engine.md#44-tile-maps).
[`Std.Game.Physics2D`](../../pascal/std/game/physics2d.md) provides [step 4.5](engine.md#45-movement-and-collisions).
[`Std.Game.Navigation`](../../pascal/std/game/navigation.md) provides [step 4.6](engine.md#46-navigation).
[`Std.Game.Ui`](../../pascal/std/game/ui.md) provides [step 4.7](engine.md#47-game-ui).
[Step 4.8](engine.md#48-reference-scenarios) combines the shared units in [Night Mail](../../pascal/std/game/jump.md),
[Beacon Watch and Lamp Relay](../../pascal/std/game/missions.md).
The [image and audio format plan](#image-and-audio-formats) covers static PNG images and MP3 audio. JPEG comes next.
Milestone 5 expands Lamp Relay into the [first settlement game](first-game.md).

## Start here

1. Read the [library boundaries](architecture.md) and the [first milestone](milestone-1/README.md).
2. Run the [window-only probes](../../pascal/std/ui/window/testing.md).
3. Use the [same Vulkan example](../../pascal/std/graphics/vulkan/example.md) on Windows and Linux.
4. Run the [pixel art example](../../pascal/std/graphics/texture.md) and [Sunset Harbor](../../pascal/std/graphics/harbor.md).
   Check the [2D drawing results](graphics.md#verification) and [sprite measurements](graphics.md#sprite-measurements).
5. Render [Harbor Chimes and stream the result](../../pascal/std/audio/examples.md).
   Check the [offline mixer measurements](audio/README.md#offline-measurements).
6. Run the [two-voice session](../../pascal/std/audio/examples.md#simulate-stereo-output).
   Then [stream music with effects](../../pascal/std/audio/examples.md#stream-music-with-effects) and check all three completion events.
7. [List the playback endpoints](../../pascal/std/audio/examples.md#play-on-a-device) and run the silent probe.
   See the [device results](../../pascal/std/audio/testing.md#device-results).
8. Run the [playback benchmark](../../pascal/std/audio/benchmark.md#measure-playback) and compare the [results](audio/playback.md).
9. Run the [headless replay](../../pascal/std/game.md#run-the-replay-example) and check the [session tests](../../pascal/std/game/testing.md).
10. Run [Night Mail](../../pascal/std/game/courier.md) with a window and compare the walk with its headless replay.
    Check the [host results](engine.md#host-verification) and [presentation results](engine.md#presentation-verification).
11. Run [Lantern Isles](../../pascal/std/game/isles.md) and check the [tile map results](engine.md#tile-map-verification).
12. Run [travel mode](../../pascal/std/game/travel.md) and check the [navigation results](engine.md#navigation-verification).
13. Run [Harbor Lights](../../pascal/std/game/harbor.md) and check the [game UI results](engine.md#game-ui-verification).
14. [Replay the three scenarios](../../pascal/std/game/testing.md#check-the-reference-scenarios).
    [Resume a patrol and a delivery](../../pascal/std/game/missions-save.md) and compare the [results](engine.md#scenario-verification).

## Delivery order

| Milestone | First usable result | Required evidence |
| --- | --- | --- |
| [1. Window and Vulkan](milestone-1/README.md) | A resizable window presents a solid color. The user can change the display mode. | [Window and presentation checks](milestone-1/verification.md) on Win32, X11 and Wayland |
| [2. 2D graphics](graphics.md) | A pixel art scene scrolls and zooms without seams. | PNG checks, pixel comparisons, draw counts, memory, frame times and resize tests |
| [3. Audio](audio/README.md) | A console program mixes a tone, overlapping WAV clips and streamed music. | Offline samples, simulated output and separate device runs |
| [4. 2D game engine](engine.md) | Real-time and turn-based games share animation, maps, sound and an in-game UI. | [Three scenarios](engine.md#48-reference-scenarios) reproduce the same state and ordered effects with and without a display. |
| [5. First game](first-game.md) | An original isometric settlement can operate, expand, save and resume. | A complete production cycle across a region boundary and a repeatable long run |

The order describes the demonstrations. Audio can run without graphics.
The first game must also run with audio disabled.

## Image and audio formats

The SDK reads [static PNG images](../../pascal/std/graphics/png.md), [WAV](../../pascal/std/audio/wav.md) and [MP3 audio](../../pascal/std/audio/mp3.md).
Steps 1 and 2 are complete. Follow the remaining steps in order across both libraries.
Milestone 5 can use the existing formats independently of this work.

| Step | Format | Required result |
| --- | --- | --- |
| 1 | [PNG](image-formats.md#1-png) | Decode static images with palettes, grayscale, transparency, all legal bit depths and Adam7 interlacing. |
| 2 | [MP3](audio/formats.md#mp3) | Decode Layer III clips and streams. Verify playback, seeking and loop boundaries. |
| 3 | [JPEG](image-formats.md#3-jpeg) | Decode baseline and progressive grayscale and color images. |
| 4 | [FLAC](audio/formats.md#later-formats) | Reconstruct lossless samples and verify exact seeks. |
| 5 | [Ogg Vorbis and Ogg Opus](audio/formats.md#later-formats) | Use one Ogg container reader for both codecs. Add Vorbis first and Opus second. |
| 6 | [WebP](image-formats.md#6-webp) | Decode static lossy and lossless images with transparency. |

Implement the decoders in FPAS without external codecs. Check each step on Windows and Linux under WSL.
Record [results and limits](#record-progress) for each format before marking it complete.

## Milestone 4 delivery order

| Steps | Result |
| --- | --- |
| [4.1. Tick and input](engine.md#41-tick-and-input) | [Replay fixed ticks and process explicit turns](../../pascal/std/game.md) with `Std.Game`. |
| [4.2. Host and effects](engine.md#42-host-and-effects) | [Run a native game window](../../pascal/std/game/desktop.md) and apply each live effect once. |
| [4.3. Presentation](engine.md#43-presentation) | [Follow an animated courier](../../pascal/std/game/courier.md#inspect-the-scene) across parallax layers. Pick the HUD and position sounds. |
| [4.4. Tile maps](engine.md#44-tile-maps) | [Build across four regions](../../pascal/std/game/isles.md) in orthogonal, isometric and both hexagonal views. |
| [4.5. Movement and collisions](engine.md#45-movement-and-collisions) | [Jump across freight stacks](../../pascal/std/game/jump.md) and replay the landings at three display rates. |
| [4.6. Navigation](engine.md#46-navigation) | [Follow a route](../../pascal/std/game/travel.md) across regions. Compare movement prices and react to obstacles. |
| [4.7. Game UI](engine.md#47-game-ui) | [Deliver cargo](../../pascal/std/game/harbor.md) with the pointer or keyboard. Test focus, capture and input over a map. |
| [4.8. Reference scenarios](engine.md#48-reference-scenarios) | Jump across platforms, patrol cities and deliver lamps. [Restore a checkpoint](../../pascal/std/game.md#save-a-step) with pending actions. |

## Scope

- Write the libraries, bindings, examples, tests and measurement tools in FPAS.
- Use the installed desktop interfaces, Vulkan loader and graphics driver described in the [platform table](architecture.md#system-interfaces).
- Keep one public API per capability. Keep OS selection inside the SDK.
- Use an FPAS event loop. Keep rendering and simulation independent of its wake frequency.
- Use installed desktop audio clients only for device access. Keep mixing and decoding in FPAS.
- Keep CUI, SDL, GLFW, other external media libraries and new C adapters out of these libraries.
- Use the [native targets](../../pascal/program-structure/native-targets.md). Additional OS and CPU targets follow the [runtime plan](../runtime-gaps.md).

## Record progress

For each step, record the tested commit, platform, active backend, command, expected result and observed result.
Record missing capabilities and failed cases separately. A build or a simulated event does not establish device support.
Publish an API in the handbook only after its implementation and tests land.
Keep this index linked from [proposals and open gaps](../README.md).
