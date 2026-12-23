# Harbor Lights

Deliver six crates to three islands. Select a destination on the sea chart or in the orders list.
Drag a crate to the island, use the drop slot or confirm a delivery with the keyboard.
The [game controls](ui.md) share the window and renderer with the chart.

## Run the example

Copy the complete [example directory](../../../../examples/std/game/harbor) to a working directory.
Use the [installed SDK](../../program-structure/bootstrap.md) in that directory.

```sh
fpas run main.fpas
fpas run main.fpas -- --turns
fpas run main.fpas -- --guide
fpas run main.fpas -- --headless
```

The default game runs at 20 ticks per second. Watch the ship, waves and lighthouse behind the panels.
Add `--turns` to advance only on a game command. Use `--guide` to start with the field guide open.
On Linux, use `--wayland` or `--x11` to select a desktop.
Add `--once` to close after the first successful frame and check the uploads, draw calls and displayed layout.
Use `--headless` to play two fixed input sequences without a window or a graphics driver.

## Choose an order

1. Start a new voyage. Pine Key needs timber. The yellow corners and the first row show the destination.
2. Select **Dispatch crate**. The first button in the dialog cancels the shipment.
   Click the chart and press Z. The destination and zoom must stay the same.
3. Press Tab and Enter to confirm. The dialog closes. Focus returns to **Dispatch crate**.
   One timber crate remains in the hold. The next order for Pine Key needs grain.
4. Drag **Grain** over the sea. Press Escape and release the button. The hold and the pier must stay the same.
   Drag the crate again and release it over **Drop Grain here**. Pine Key now has two deliveries.
5. Select **Sun Cape** on the chart. The highlight moves to its row.
   Supply the other two islands. At six deliveries, choose **New voyage** to play again.

| Island | First order | Second order |
| --- | --- | --- |
| Pine Key | Timber | Grain |
| Sun Cape | Grain | Cloth |
| Reef Bay | Cloth | Timber |

Each island accepts the cell at its pier and the eight cells around it.
A wrong crate or a drop in open water leaves the manifest unchanged.
The application checks the order again when the game processes the action.

## Use the controls

| Control | Action |
| --- | --- |
| **Cargo** | Hide or show the hold without taking a turn. |
| **Field guide** | Open a modal panel. Use the wheel, scroll bar or Page Down to read the next lines. |
| **Menu** | Open the guide, start a new voyage or quit. Select **Menu** again to close the menu. |
| **Zoom** or Z | Switch between the full chart and a closer view of the selected island. The HUD stays in place. |
| Tab or Shift+Tab | Move focus. Disabled controls do not take focus. |
| Up or Down | Move between orders or menu rows. Enter confirms the highlighted row. |
| Enter or Space | Activate the focused control. Use this to choose a crate and confirm a dispatch without the pointer. |
| Escape | Cancel a drag, dismiss a dialog or close the game. |

Hover over a crate or the orders list to see a tooltip.
The list follows the map selection while it lacks focus. While the list has focus, the player can browse rows before committing a choice.

### Complete a voyage with the keyboard

1. Start with `--turns`. Press Tab nine times to focus **Dispatch crate**.
2. Press Enter, Tab and Enter to confirm a shipment. Repeat the three keys to complete Pine Key.
3. Press Shift+Tab to reach the list. Press Down, Enter and Tab to select Sun Cape and focus **Dispatch crate**.
   Confirm two shipments. Repeat this step for Reef Bay.

The six shipments and two changes of destination take eight steps. The report must show zero chart clicks.

## Check the result

The headless run must print these two lines.

```text
Turns 6 delivered 6 chart clicks 0
Live ticks 4 delivered 1 focus restored
```

The first run opens the guide over a valid map cell. It scrolls the page, cancels a drag and rejects a wrong delivery.
Six valid drops then consume exactly six turns. The chart receives no click.
The second run advances three ticks with the confirmation dialog open.
A click and the zoom key stay inside the dialog. Confirmation delivers one crate on tick four.

With a window, the report includes the step, delivery and chart click counts, accepted UI commands and presentation counters.
Expect two uploads and two draw calls for the chart and UI. Window events affect the frame count.
With `--once --turns`, expect step zero. With `--once --guide`, expect `Modal [manual] zoom 1`.

## Follow the source

| File | Responsibility |
| --- | --- |
| [Entry point](../../../../examples/std/game/harbor/main.fpas) | Select the run mode, bind the desktop callbacks and report results. |
| [Game loop](../../../../examples/std/game/harbor/harbor/play.fpas) | Start the session and map unconsumed input to game actions. |
| [Manifest](../../../../examples/std/game/harbor/harbor/manifest.fpas) | Keep inventory, port selections and delivery rules in the game model. |
| [Panels](../../../../examples/std/game/harbor/harbor/panels.fpas) | Describe the HUD, hold, list, menu, help and confirmation controls. |
| [Orders](../../../../examples/std/game/harbor/harbor/orders.fpas) | Translate [signals](ui-input.md#handle-a-signal) into local changes and accepted commands. |
| [Chart](../../../../examples/std/game/harbor/harbor/chart.fpas) | Draw the route, islands, ship and current destination. |
| [Atlas](../../../../examples/std/game/harbor/harbor/art/atlas.fpas) | Build the chart image in memory. |
| [Pixel drawing](../../../../examples/std/game/harbor/harbor/art/ink.fpas) | Supply colors and shapes for the atlas. |
| [Islands](../../../../examples/std/game/harbor/harbor/art/islands.fpas) | Draw the terrain, buildings and piers. |
| [Replay](../../../../examples/std/game/harbor/harbor/checks.fpas) | Compare both input sequences with their expected game and UI states. |

[Game tests](testing.md#check-game-controls) · [Verification results](../../../future/game/engine.md#game-ui-verification)
