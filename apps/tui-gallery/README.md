# TUI Gallery

Explore ten keyboard workflows in a terminal. The gallery uses `Std.Ui.Tui` and `Std.Ui.Mvu`.
Start at 80 columns and 25 rows. At 56 columns, the menu and the active page share the same space.

![Build steps and details at 80 columns and 25 rows](docs/images/layout.png)

## Build and run

Put the native FPAS SDK directory on `PATH`. Run these commands from this directory on Linux.

```sh
mkdir -p .temp-data
fpas build tui-gallery.fpasproj .temp-data/tui-gallery
./.temp-data/tui-gallery
```

In Windows PowerShell, run these commands from the same directory.

```powershell
New-Item -ItemType Directory -Force .temp-data
fpas build tui-gallery.fpasproj .temp-data/tui-gallery.exe
.\.temp-data\tui-gallery.exe
```

[Entry point](src/main.fpas) · [Program](tui-gallery.fpasproj) · [Units](gallery.fpasproj) · [Workspace](tui-gallery.workspace)

## Gallery navigation

Start on Layout. The sidebar stays visible from 76 columns. Below that width, press Left or activate Menu.
Use Up and Down to move through the sidebar. In the compact menu, press Enter to open a page.
Press Right or Tab to focus the first control on the current page.
Shift+Tab from that control returns to the current page in the sidebar or to Menu.
The arrow marks the current page. Inverted colors show which control receives keyboard input.
When you close the search with Escape, focus returns to the control that opened it.

| Key | Action |
| --- | --- |
| Tab or Shift+Tab | Move between visible controls. |
| Enter, Space or left click | Activate a control. |
| Ctrl+K | Search page names. Type part of a name, choose a result and press Enter. |
| Ctrl+T | Switch between light and dark. |
| Escape | Cancel the current operation or return to navigation. |
| q | Exit when no editor, dialog or search owns the key. |

The bottom bar shows shortcuts for the active task. Each page keeps its committed values when you leave it.
The [page router](src/gallery/app/pages.fpas) supplies a function that converts each page event to an application message.
Pages use this function when they create an interactive control. Text and layout elements need no conversion.
Use the separate `grid` argument to see the [responsive grid](src/gallery/pages/grid/view.fpas) without the sidebar.

[Catalog](src/gallery/shared/catalog.fpas) · [Theme](src/gallery/shared/theme.fpas) ·
[Sidebar](src/gallery/app/sidebar.fpas) · [Screen](src/gallery/app/view.fpas) ·
[State](src/gallery/app/state.fpas) · [Update](src/gallery/app/update.fpas) · [Keys](src/gallery/app/keys.fpas)

## Layout

Press Right to enter the build list. Move with Up, Down, Home, End, Page Up and Page Down.
The scroll indicator follows the visible range. Enter opens the selected step.
Click a step to highlight it. Click the highlighted step again to open it.
Move to another step to compare the cursor with the last opened item.

[View](src/gallery/pages/layout/view.fpas) · [Build steps](src/gallery/pages/layout/list.fpas)

## Text

Switch between full width and 30 cells. Inspect word wrapping, bold text, underlining and inverse colors.
Use the two buttons to change the theme and accent throughout the gallery.

![A report with adjustable line length](docs/images/text.png)

[View](src/gallery/pages/text/view.fpas) · [Word wrapping](src/gallery/shared/lines.fpas)

## Actions

Add a job with Insert or run one with Delete. The queue holds 20 jobs.
Press F3 to open the command menu. Use the arrow keys to select a command.
Press Enter to apply it or Escape to cancel.

![Job queue with an action row and keyboard shortcuts](docs/images/actions.png)

[View](src/gallery/pages/actions/view.fpas) · [State](src/gallery/pages/actions/state.fpas) · [Update](src/gallery/pages/actions/update.fpas)

## Inputs

Press Enter on a field label or click the label or value to start editing.
Use Left, Right, Home and End to move the caret.
Hold Shift to select text. Ctrl+A selects the whole draft. Delete and Backspace remove complete graphemes.
Press F2 to save or Escape to discard the draft.

- In Name, press Enter to save a single line.
- In Seats, type a number from 0 to 99. Up and Down change it by one. Hold Shift for steps of ten.
- In Search projects, type `eac` to find Beacon. The results change as you type.
- In Notes, press Enter to insert a line break. Use Up and Down to move between lines.

![The name editor with a selected surname](docs/images/inputs.png)

[View](src/gallery/pages/inputs/view.fpas) · [State](src/gallery/pages/inputs/state.fpas) · [Update](src/gallery/pages/inputs/update.fpas)

## Selection

Use Tab to move between the checkbox, radio group and two searchable lists.
Press Space to toggle email notifications. Use Up and Down to choose a digest frequency.
You can also click an individual frequency.

Press Enter to open Language or Teams. Type to filter the list and use the arrow keys to highlight a match.
Click a match to choose a language or toggle a team.
In Teams, press Space to toggle each highlighted team. Enter accepts the selection. Escape discards pending changes.

![Searchable team checklist](docs/images/selection.png)

[View](src/gallery/pages/selection/view.fpas) · [State](src/gallery/pages/selection/state.fpas) ·
[Update](src/gallery/pages/selection/update.fpas) · [Tests](tests/selection.fpas)

## Navigation

Press Tab to focus a report tab. Press Enter to display it.
The active tab keeps its marker when focus moves. Activate Find a page to open the command palette.

![Build report tabs and the page search action](docs/images/navigation.png)

[View](src/gallery/pages/navigation/view.fpas)

## Data

The table shows six rows at a time from 2,000 sample records.
Click a row to focus it, or press Right from the sidebar. Up and Down move the highlight.
Click a checkbox or press Space to toggle a record. Moving the highlight preserves checked records.
Click a column heading to sort, or click the filter line to start a search.
Page Up and Page Down move by six rows. Home and End jump to the first and last rows.

| Key | Action |
| --- | --- |
| n, t, c or s | Sort by name, team, commits or score. Repeat to reverse the order. |
| Space | Toggle the current record. |
| Shift+Up or Shift+Down | Select a range. |
| Ctrl+A | Select all matching rows. |
| / | Preview a filter by name or team. Press Enter to apply it. |
| Enter | Type a replacement name and press Enter to save. |
| Escape | Cancel an edit, remove a filter or clear the selection. |

Press Tab to focus the file tree. Move with Up and Down.
Press Enter to expand a folder or inspect the path of a file.
Click a tree row to focus and open it.

![Sortable table with a filter and a file tree](docs/images/data.png)

[View](src/gallery/pages/datagrid/view.fpas) · [State](src/gallery/pages/datagrid/state.fpas) ·
[Update](src/gallery/pages/datagrid/update.fpas) · [Sample records](src/shared/people.fpas) · [Tests](tests/datagrid.fpas)

## Dialogs

Enter name accepts a nonempty project name. Confirm reset restores the default name after confirmation.
The confirmation starts on Cancel. Escape closes a dialog and restores focus to its button.

Choose path reads the current folder in a background task.
Use the arrow keys or type an initial to find an entry. Click an entry or press Enter to open a folder or select a file.
Backspace opens the parent folder. F2 selects the current folder.
The gallery keeps the path in memory and leaves the files unchanged.

![Confirmation, text entry and path selection](docs/images/dialogs.png)

[View](src/gallery/pages/dialogs/view.fpas) · [State](src/gallery/pages/dialogs/state.fpas) ·
[Update](src/gallery/pages/dialogs/update.fpas) · [Directory reads](src/gallery/pages/dialogs/load.fpas) · [Tests](tests/dialogs.fpas)

## Feedback

Start indexing runs a simulated batch of 20 files. Each reply advances the progress bar and spinner.
Cancel stops the batch. Start it again to see the completion message.
Use the warning link to dismiss or restore the notice.

![Progress, a job action and a storage warning](docs/images/feedback.png)

[View](src/gallery/pages/feedback/view.fpas) · [State](src/gallery/pages/feedback/state.fpas) · [Update](src/gallery/pages/feedback/update.fpas)

## Visualization

Compare the seven daily build totals as bars, a sparkline and shaded cells.
Activate the last line to inspect the next day. Each row includes the exact count.

![Seven days of build activity](docs/images/visualization.png)

[View](src/gallery/pages/charts/view.fpas)

## Screen test

```sh
fpas check tui-gallery.workspace
fpas test --filter Events tests/tui-gallery-tests.fpasproj
fpas test --jobs 1 tui-gallery.workspace
```

The [headless driver](tests/driver.fpas) sends key and mouse events through the gallery at 80 × 25 and 56 × 25 cells.
The `Events` filter runs these tests without starting a terminal.
Each page must have a visible Tab cycle that works in both directions after a resize.
Check the committed model, focus and visible result when you add a control.

| Workflow | Headless tests |
| --- | --- |
| Sidebar, search, report tabs and focus on every page | [Navigation](tests/navigationevents.fpas) |
| Scrolling and opening build steps | [Layout](tests/layoutevents.fpas) |
| Wrapping, themes, accents and daily totals | [Text and visualization](tests/displayevents.fpas) |
| Buttons, queue limits and the command menu | [Actions](tests/actionevents.fpas) |
| Name, seats, live search and notes | [Inputs](tests/inputevents.fpas) |
| Checkbox, radio group and searchable lists | [Selection](tests/selectionevents.fpas) |
| Sorting, filtering, row selection, renaming and file tree | [Data](tests/dataevents.fpas) |
| Confirmation, name validation, files and folders | [Dialogs](tests/dialogevents.fpas) |
| Job cancellation, progress and warnings | [Feedback](tests/feedbackevents.fpas) |

The full suite also starts the executable in a pseudoterminal. It uses `fpas` from `PATH` for nested builds.
Set `FPAS_APP_TEST_COMPILER` to an absolute compiler path to select another SDK.
The screen tests drive the executable at 80 × 25 and 56 × 25 cells and resize the terminal.
The table tests also check mouse and keyboard interaction at 130 × 36 cells.
The illustrations show the gallery's headless frames at 80 × 25 cells with Cascadia Mono.

[Test project](tests/tui-gallery-tests.fpasproj) · [Build helper](tests/build.fpas) ·
[Keyboard and pointer tests](tests/screen.fpas) · [Grid checks](tests/gridscreen.fpas)
