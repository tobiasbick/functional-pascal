# CUI upstream bugs

Use the [reporting skill](../../.agents/skills/cui-upstream/SKILL.md) to check one case before filing it.
The revision identifies the original observation. The [native snapshot](../../third-party/cui/UPSTREAM.md) and current upstream can differ.
A case can concern a CUI feature that native FPAS does not expose.

## How to read the queue

- **Check** means that the current reproduction and upstream report status need verification.
  An empty issue field does not establish that the bug is new.
- **Ready** means that a reproduction on the current upstream commit and a duplicate search support a report.
- **Reported** requires an issue or pull request link. **Fixed** requires a verified upstream commit and test result.
- **Blocked** requires a reason, such as a missing backend. **Local** means that the fault belongs to the integration.

Keep the IDs and anchors stable. Assign new IDs above the largest existing number. Leave gaps intact.
When the evidence changes, update the status and record the date, exact tested commit, platform and links in the last column.
Keep full output and drafts in `.temp-data/cui-NNN/`. Use the [review checklist](cui-checklist.md) for a proposed fix.

## App API proposals

The [GUI host](../pascal/std/ui/gui/host.md#native-window-loop) used these APIs before moving to [`Std.Ui.Window`](../pascal/std/ui/window.md). They remain here for upstream tracking.

| ID | Revision | Requested behavior | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-180"></a>CUI-180 | `5f1f2f0` | Let loop-form apps draw live frames during a window resize with `cui_app_set_live_frame`. | Fixed | 2026-12-16, [#201](https://github.com/yappologistic/CUI/issues/201), [#203](https://github.com/yappologistic/CUI/pull/203). Upstream `3416c9f`, `f26bc3d` and `33d1fe9`. `cui_test_live_frame_win32` passed on `bb7793b` with MSVC Debug. |
| <a id="cui-181"></a>CUI-181 | `5f1f2f0` | Let apps intercept a close request and ask the user before they quit. | Fixed | 2026-12-16, [#202](https://github.com/yappologistic/CUI/issues/202), [#204](https://github.com/yappologistic/CUI/pull/204). Upstream `a26971f` through `bf909b5`. Win32 `cui_test_app_events` passed on `bb7793b` with MSVC Debug. |
| <a id="cui-182"></a>CUI-182 | `5f1f2f0` | Wake an idle app from a worker with `cui_app_wake`. | Fixed | 2026-12-16, [#197](https://github.com/yappologistic/CUI/issues/197), [#210](https://github.com/yappologistic/CUI/pull/210). Upstream `edaf49c` through `4d2b500`. `cui_test_app_wake` passed on `bb7793b` with MSVC Debug on Windows. [burinc tested the proposal on macOS](https://github.com/yappologistic/CUI/issues/197#issuecomment-7713981060). |

## Distribution proposals

| ID | Revision | Requested behavior | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-187"></a>CUI-187 | `ecebbd1` | **Add optional native Wayland, Vulkan and Direct3D 12 support to the single-file distribution.** Support both the `cui.h` and `cui.c` pair and the standalone `cui_single.h` header. Applications then do not need to copy extra CUI sources (see the [core-only build](../../third-party/cui/UPSTREAM.md#core-only-build)). Keep the default dependencies unchanged. | Ready | 2026-12-20, Ubuntu x86-64 under WSL. Ran `python3 tools/amalgamate.py` on [upstream](https://github.com/yappologistic/CUI/blob/ecebbd1b20796a94dc4af1e2500dfabad5bb6e3f/tools/amalgamate.py#L38-L68). Both outputs omit all three implementations, as [documented](https://github.com/yappologistic/CUI/blob/ecebbd1/docs/platform.md#L13). A search of open and closed issues and PRs for the generator, single-file builds and these backends found no matching proposal. On 2026-12-23 the `480abe6` generator still omitted these implementations. The separate Wayland backend also needs `cui_wayland_keymap.h`. |

## Progress, lists and charts

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-026"></a>CUI-026 | `6864776` | **A narrow progress fill can extend beyond its track.** A solid progress fill can be wider than its track when the track is narrower than its height. CUI uses the height as the minimum fill width. | Check | — |
| <a id="cui-027"></a>CUI-027 | `6864776` | **Enlarging a virtual list can leave the new area empty.** The virtual list determines its visible range before the new height is laid out. With 100 rows of 36 units, increasing the height from 120 to 620 units without input still builds rows 0 through 5 and leaves the lower area empty. CUI reports no redraw pending. On the next frame the list builds rows 0 through 19. | Check | — |
| <a id="cui-028"></a>CUI-028 | `6864776` | **A single sample puts the line chart crosshair at the window edge.** The line chart computes the horizontal crosshair position only for series with at least two samples. Hovering a chart with one sample draws its crosshair at the window's left edge. | Check | — |
| <a id="cui-029"></a>CUI-029 | `6864776` | **A pattern meter can retain an obsolete selection.** The pattern meter can keep a keyboard selection that refers to a removed part. The readout can use the obsolete selection when the parts change. | Fixed | 2026-12-16, [#211](https://github.com/yappologistic/CUI/issues/211), [#212](https://github.com/yappologistic/CUI/pull/212). Upstream `2373086`. `cui_test_dither` passed on `bb7793b` with MSVC Debug on Windows. |
| <a id="cui-030"></a>CUI-030 | `6864776` | **Bars can extend outside a fixed value range.** Bars can paint beyond the plot when their values fall outside the fixed value range. | Check | — |

## Actions and editing

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-031"></a>CUI-031 | `6864776` | **A toggle can lose keyboard focus when its glyph changes.** The theme toggle changes its glyph and tooltip when the appearance changes. CUI derives the button ID from those values. The next Enter key does not activate the toggle until focus returns. | Check | 2026-12-18, Linux x86-64, headless, `bb7793b`. The [theme toggle](https://github.com/yappologistic/CUI/blob/bb7793b/src/cui_actions.c#L574-L584) has focus on pointer release. The [button ID](https://github.com/yappologistic/CUI/blob/bb7793b/src/cui_widgets.c#L445-L449) changes on the next frame and the toggle loses focus before Space. The [gallery diagnostic](../../apps/gui-gallery/tests/diagnostics/theme.fpas) still failed on `f6e58e6` on Windows and Linux x86-64 on 2026-12-28. |
| <a id="cui-033"></a>CUI-033 | `6864776` | **The split chevron can reopen its menu on the same click.** Pressing the chevron of an open split menu can close the popup as an outside press. Releasing the chevron reopens it. | Fixed | 2026-12-28, Windows and Linux x86-64, `f6e58e6`. [111ed12](https://github.com/yappologistic/CUI/commit/111ed12). The split button test clicks the open chevron and checks that the menu stays closed. |
| <a id="cui-034"></a>CUI-034 | `6864776` | **A disabled split button can keep accepting menu input.** An open split menu can accept Enter after the split button becomes disabled. The gallery uses enabled split buttons. | Check | — |
| <a id="cui-035"></a>CUI-035 | `6864776` | **The Actions save example keeps the Saved caption after its timeout.** The Actions page draws the Saved state before it updates the model to Idle. The page stops requesting frames at the same time. Saved can remain visible until input requests a new frame. | Check | — |
| <a id="cui-036"></a>CUI-036 | `6864776` | **Undo can restore a canceled inline edit.** Escape cancels an inline edit and leaves the undo history attached to the field. Undo can restore the canceled text when the same field opens again. | Check | — |
| <a id="cui-037"></a>CUI-037 | `6864776` | **A short emoji history can split a UTF-8 character.** The recent emoji buffer can truncate a selected emoji that exceeds the available capacity. The buffer may end inside a UTF-8 character. | Check | — |
| <a id="cui-038"></a>CUI-038 | `6864776` | **Shortcut recording can drop a modifier released in the same frame.** The recorder reads the current modifier state when it consumes a pending key press. If the modifier is released before that frame, the recorder can store the key without the modifier. | Fixed | 2026-12-28, Windows and Linux x86-64, `f6e58e6`. [120cd09](https://github.com/yappologistic/CUI/commit/120cd09). A recorder probe pressed Ctrl+Shift+K and released all keys before the frame. The recorded modifier mask was 3 (Ctrl and Shift). |
| <a id="cui-039"></a>CUI-039 | `6864776` | **Extremely small scrub steps can jump to a range endpoint.** Native fine scrubbing divides the value by the fine increment before rounding. An extreme ratio can exceed the range of single-precision arithmetic and send the value to the wrong endpoint. | Check | — |
| <a id="cui-040"></a>CUI-040 | `6864776` | **Clicking a money field can retain grouping in its draft.** Pointer focus can leave thousands separators in the editable draft. Keyboard focus through Tab removes them. This changes which character Delete removes at the same cursor position. | Check | — |
| <a id="cui-184"></a>CUI-184 | `bb7793b` | **A focused number field keeps an obsolete draft after an external value change.** Focus a field that contains `3`. Set the model value to `7` and present one frame. Type `1`. The field returns `31` instead of `71`. | Check | 2026-12-18, Linux x86-64, headless, `bb7793b`. [`cui_number_ex`](https://github.com/yappologistic/CUI/blob/bb7793b/src/cui_textedit.c#L1099-L1104) skips the draft update while the field has focus. The [gallery diagnostic](../../apps/gui-gallery/tests/diagnostics/number.fpas) still failed on `f6e58e6` on Windows and Linux x86-64 on 2026-12-28. |

## Pickers and capture

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-041"></a>CUI-041 | `6864776` | **A small time dial can select the wrong hour.** A 24-hour dial with a small diameter can place the inner hour ring on the opposite side of the center from its hit targets. | Check | — |
| <a id="cui-042"></a>CUI-042 | `6864776` | **Space in the multi-select search can change an item.** Space can enter a character in the search field and toggle the highlighted checkbox in the same frame. | Fixed | 2026-12-20, [#217](https://github.com/yappologistic/CUI/issues/217) and [PR #220](https://github.com/yappologistic/CUI/pull/220) closed. Upstream `39ebf06` and `b744bfc`. 2/2 [native diagnostics](../../tests/native/gui/diagnostics.fpas) passed on `ecebbd1` on Windows and Linux x86-64. |
| <a id="cui-043"></a>CUI-043 | `6864776` | **Enter can change a selection while the popup closes.** Enter can toggle a highlighted item in the multi-select popup during its closing animation. Enter can also select a model while the composer menu closes or after the composer becomes disabled. | Fixed | 2026-12-20, [#218](https://github.com/yappologistic/CUI/issues/218) and [PR #221](https://github.com/yappologistic/CUI/pull/221) closed. Upstream `b22c31e`, `0c5b95d` and `375f5b8`. 5/5 [native diagnostics](../../tests/native/gui/diagnostics.fpas) passed on `ecebbd1` on Windows and Linux x86-64. |
| <a id="cui-186"></a>CUI-186 | `ecebbd1` | **Enter can select a fading menu item when the disabled stack is full.** Wrap `cui_menu` in 32 calls to `cui_push_disabled(ui, false)`. Enable animations. Open the menu by mouse, move the pointer away and wait 30 frames at 60 Hz. Press Down, then Escape. Clear focus with `cui_focus_id(ui, 0)` and press Enter on the next frame. The first item fires. | Ready | 2026-12-23, `bb7793b`, `ecebbd1` and `480abe6`, Windows and Linux x86-64. No selection with 0, 30 or 31 scopes or without clearing focus. The [overflow rule](https://github.com/yappologistic/CUI/blob/ecebbd1/tests/test_main.c#L613-L635) keeps the enabled parent state. The [closing popup](https://github.com/yappologistic/CUI/blob/ecebbd1/src/cui_overlay.c#L149-L151) cannot disable its rows. Discussed in [PR #221](https://github.com/yappologistic/CUI/pull/221#issuecomment-7876033580). No separate match in open or closed issues and PRs for menu dismissal, `cui_push_disabled` or disabled stack overflow. |
| <a id="cui-044"></a>CUI-044 | `6864776` | **A second calendar can replace the beginning of a range.** The calendar tracks endpoint selection per control. When two controls share a range, a second control can interpret the next selection as a new start. | Check | — |
| <a id="cui-045"></a>CUI-045 | `6864776` | **Two months can show the same month for one frame.** Navigating back in the two-month range calendar from December and January can render December twice during the activation frame. The next frame shows November and December. | Check | — |
| <a id="cui-046"></a>CUI-046 | `6864776` | **A clipped file target can accept a drop outside its visible area.** A dropzone or avatar uses the full control bounds for file drag feedback and drop handling. A clipped part can still respond. | Check | — |
| <a id="cui-047"></a>CUI-047 | `6864776` | **Browse activation can mask an accepted avatar drop.** A valid drop can replace the avatar texture in the same frame as a browse activation. CUI can return the browse result after the replacement. | Check | — |
| <a id="cui-185"></a>CUI-185 | `bb7793b` | **Escape does not restore keyboard focus to the multi-select trigger.** Open a searchable multi-select. Press Escape while the search field has focus. After the popup closes, the trigger still lacks focus. | Check | 2026-12-28, Windows and Linux x86-64, headless. [`RestoreTriggerAfterEscape`](../../tests/native/gui/diagnostics.fpas) still fails on `f6e58e6` as it did on [the baseline and isolated fixes](gui-behavior-tests.md#phase-2--isolated-regression-tests-implemented). |

## Disclosure and reading

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-048"></a>CUI-048 | `6864776` | **Enter can confirm a question after focus leaves the popover.** Enter can accept a confirmation after Tab moves focus to another control. | Check | — |
| <a id="cui-049"></a>CUI-049 | `6864776` | **A hidden part can retain keyboard focus.** Changing the text so it fits its line limit can leave focus on the missing link. If the link returns, Space can activate it. Palette swatches, Shuffle and the seed lock can also keep focus while hidden. | Check | — |
| <a id="cui-050"></a>CUI-050 | `6864776` | **A focused inline link has no visual focus indicator.** Tab can give a link focus without changing its appearance. | Check | — |
| <a id="cui-051"></a>CUI-051 | `6864776` | **A held pointer can request repeated hover card frames.** Holding the pointer button suppresses card opening. Once the delay passes, CUI can still request an immediate frame. | Fixed | 2026-12-20, [#219](https://github.com/yappologistic/CUI/issues/219) and [PR #222](https://github.com/yappologistic/CUI/pull/222) closed. Upstream `27dbd95` and `dcb8977`. 2/2 [native diagnostics](../../tests/native/gui/diagnostics.fpas) passed on `ecebbd1` on Windows and Linux x86-64. |
| <a id="cui-052"></a>CUI-052 | `6864776` | **The banner action does not show keyboard focus.** Tab focuses the banner action. The action paints its hover underline and has no keyboard focus indicator. | Check | — |
| <a id="cui-053"></a>CUI-053 | `6864776` | **The focus ring covers a completed checklist step marker.** Keyboard focus on a completed step can hide its circle and check mark. | Check | — |
| <a id="cui-054"></a>CUI-054 | `6864776` | **A jump can land at the wrong offset during a scroll.** Outline navigation can combine an anchor from the last layout with a viewport offset from the current frame. If scrolling also moves the viewport in that frame, the jump can miss its heading. | Check | — |
| <a id="cui-055"></a>CUI-055 | `6864776` | **The outline can highlight the old section after a jump.** A jump with reduced motion can move the article and leave the active marker on the old section until another frame. | Check | — |

## Data grids and code

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-056"></a>CUI-056 | `6864776` | **A row checkbox can lose the range selection origin.** A row checkbox can set the internal range origin after CUI publishes the supplied anchor value. A controlled grid can apply the old anchor on the next frame. | Fixed | 2026-12-28, Windows and Linux x86-64, `f6e58e6`. [0706a9c](https://github.com/yappologistic/CUI/commit/0706a9c). `test_grid_shift_checkbox` verifies the new anchor and range with both controlled and internal selection. |
| <a id="cui-057"></a>CUI-057 | `6864776` | **An initial grid cursor can stay outside the viewport.** A grid can accept an initial cursor beyond the realized rows and leave the viewport at the top. | Check | — |
| <a id="cui-058"></a>CUI-058 | `6864776` | **A restored tree chevron can activate from an old press.** A chevron can disappear while pressed and return before release. Release can then toggle the restored chevron. | Check | — |
| <a id="cui-059"></a>CUI-059 | `6864776` | **Enter can edit a hidden grid column.** The native editor can start in a priority-hidden column when Enter activates a row. | Check | — |
| <a id="cui-060"></a>CUI-060 | `6864776` | **Undo can restore a discarded grid draft.** Undo history can survive after Escape cancels a grid edit. Undo in a later session can restore the earlier draft. | Check | — |
| <a id="cui-061"></a>CUI-061 | `6864776` | **The graphical filter value list requires a pointer.** A focused filter chip opens the value list with Enter. The value rows accept pointer input. Arrow keys and Enter do not select a value. | Check | — |
| <a id="cui-062"></a>CUI-062 | `6864776` | **A column added to a live grid can stay at zero width.** The first layout initializes column widths. A later column can retain a zero width. | Check | — |
| <a id="cui-063"></a>CUI-063 | `6864776` | **Plain code can omit indented lines.** The plain code renderer can skip a line that starts with indentation. | Check | — |
| <a id="cui-064"></a>CUI-064 | `6864776` | **Mixed tab and space indentation can shift code.** Leading tabs mixed with spaces can render at a different position from the equivalent space indentation. | Check | — |
| <a id="cui-065"></a>CUI-065 | `6864776` | **Code blocks and JSON viewers can stay at the old scroll offset.** Replacing the content of a scrolled code block or JSON viewer can leave the new content outside the viewport until another frame. | Check | — |

## Media and themes

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-066"></a>CUI-066 | `6864776` | **An empty card stack can receive keyboard focus.** An empty card stack creates a focusable target without a visible card. | Check | — |
| <a id="cui-067"></a>CUI-067 | `6864776` | **A pointer drag and an arrow key can dismiss two cards.** An arrow key can dismiss a card during a pointer drag. Releasing the pointer can dismiss the next card. | Check | — |
| <a id="cui-068"></a>CUI-068 | `6864776` | **A disabled image viewer can consume wheel input.** A disabled image viewer can intercept the wheel inside a scrollable container. | Check | — |
| <a id="cui-069"></a>CUI-069 | `6864776` | **The minimum crop size can break a fixed aspect ratio.** The cropper can clamp each side independently. Near the minimum size, the resulting rectangle can have a different aspect ratio. | Check | — |
| <a id="cui-070"></a>CUI-070 | `6864776` | **Hovering an avatar can leave the presence row collapsed.** An avatar can receive hover input while the presence row remains collapsed. | Fixed | 2026-12-28, Windows and Linux x86-64, `f6e58e6`. [369e69c](https://github.com/yappologistic/CUI/commit/369e69c). `test_presence_spread` verifies expansion and stable width over both ends of the avatar row. |
| <a id="cui-071"></a>CUI-071 | `6864776` | **The card stack has no visible keyboard focus.** The top card can receive keyboard focus with no visible indicator. | Check | — |
| <a id="cui-072"></a>CUI-072 | `6864776` | **A counter can split a UTF-8 character.** The counter sends each byte of an affix to the text renderer separately. | Check | — |
| <a id="cui-073"></a>CUI-073 | `6864776` | **A short ticker can leave a blank region.** The ticker builds three copies of its items. A short set can leave space to the right of the strip. | Check | — |
| <a id="cui-074"></a>CUI-074 | `6864776` | **A carousel slide can retain its previous width.** The carousel uses the viewport width from the previous frame. A change to the container width can leave the active slide at the old size until another frame. | Check | 2026-12-28, Windows and Linux x86-64, headless, `f6e58e6`. After a resize from 800 to 480 points, a full-width child measured 800 on the first frame and 480 on the next. [Slide width](https://github.com/yappologistic/CUI/blob/f6e58e6/src/cui_media.c#L60-L63) still uses the previous viewport. |
| <a id="cui-075"></a>CUI-075 | `6864776` | **A hovered child can leave carousel auto-advance active.** An interactive child can receive hover input while the carousel continues to advance. | Fixed | 2026-12-28, Windows and Linux x86-64, `f6e58e6`. [4e4962a](https://github.com/yappologistic/CUI/commit/4e4962a). With a 0.5 s delay, a hovered button held slide 0 for 60 frames at 60 Hz. The carousel advanced to slide 1 after the pointer left. |
| <a id="cui-076"></a>CUI-076 | `6864776` | **Resting shadows can retain the previous theme strength.** A switch from light to dark keeps the light theme's resting shadow. The lower cards of the Social and media deck and the Motion player use that shadow. | Check | — |

## Planning

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-077"></a>CUI-077 | `6864776` | **A week calendar drag can lose its final movement.** The week calendar can ignore a pointer move and release delivered in one frame. | Check | — |
| <a id="cui-078"></a>CUI-078 | `6864776` | **Weekday captions can disagree with the start date.** The week calendar always starts its weekday captions on Monday. The dates come from the supplied start date. | Check | — |
| <a id="cui-079"></a>CUI-079 | `6864776` | **Gantt ignores the height option.** Gantt uses the combined height of the header and task rows. | Check | — |
| <a id="cui-080"></a>CUI-080 | `6864776` | **Month selection can fail for a date before 1970.** The month calendar treats negative Unix day numbers as missing dates. | Check | — |
| <a id="cui-081"></a>CUI-081 | `6864776` | **Focusing the month grid can navigate away from the displayed month.** The grid can restore a focus day from another month on Tab. | Check | — |
| <a id="cui-082"></a>CUI-082 | `6864776` | **Kanban can report a drop for a card that left its source column.** The drag retains the source column after the application removes or transfers the card. | Check | — |
| <a id="cui-083"></a>CUI-083 | `6864776` | **Gantt can retain its old layout after a width change.** A container resize can leave the Gantt chart in its old narrow or wide layout. | Check | — |
| <a id="cui-084"></a>CUI-084 | `6864776` | **Dragging a long appointment can produce a negative start time.** The week calendar can produce a negative start time if the event is longer than the visible time range. | Check | — |
| <a id="cui-085"></a>CUI-085 | `6864776` | **A keyboard lift can retain input after focus moves.** A lifted Kanban card can consume Enter after Tab moves focus to another control. | Check | — |
| <a id="cui-086"></a>CUI-086 | `6864776` | **A disabled week calendar can consume wheel input.** The disabled week calendar can intercept wheel input. | Check | — |

## Chart interaction

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-087"></a>CUI-087 | `6864776` | **Heatmap gaps can activate adjacent cells.** The heatmap and calendar heatmap can highlight or activate a cell from the gap next to it. | Check | — |
| <a id="cui-088"></a>CUI-088 | `6864776` | **The candlestick cursor can outlive its selected period.** Replacing the period series can leave a stale keyboard cursor. | Check | — |
| <a id="cui-089"></a>CUI-089 | `6864776` | **Waffle gaps can activate adjacent squares.** A pointer in the gap between squares can highlight or activate a nearby square. | Check | — |
| <a id="cui-090"></a>CUI-090 | `6864776` | **Funnel ignores the height option.** The funnel uses fixed stage and connector heights for every value of `cui_funnel_opts.height`. | Check | — |
| <a id="cui-091"></a>CUI-091 | `6864776` | **Bar list input can follow the target rank during an animation.** A moving row can appear under the pointer while the native hit uses the destination rank. | Check | — |
| <a id="cui-092"></a>CUI-092 | `6864776` | **A passive radial gauge can intercept card input.** A radial gauge registers a hit on its face. An enclosing card can then miss pointer input. | Check | — |
| <a id="cui-093"></a>CUI-093 | `6864776` | **A wrapped radar legend can overlap the next widget.** The radar chart reserves one legend row. Long series names can wrap below the chart. | Check | — |
| <a id="cui-094"></a>CUI-094 | `6864776` | **Activity rings can accept input on an undrawn ring.** A ring that has no space to draw can still receive pointer input inside the chart. | Check | — |

## Motion

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-096"></a>CUI-096 | `6864776` | **Loaders keep moving with reduced motion.** The loader advances and requests more frames when reduced motion is on. | Check | — |
| <a id="cui-097"></a>CUI-097 | `6864776` | **The typewriter caret does not blink.** The typewriter draws the caret at constant opacity while text appears. | Check | — |
| <a id="cui-098"></a>CUI-098 | `6864776` | **Text reveal groups words across tabs and newlines.** Only ASCII spaces start a new step in the text reveal. A tab or newline can group adjacent words into one step. | Check | — |
| <a id="cui-099"></a>CUI-099 | `6864776` | **Keyboard focus can replace the waveform.** A keyboard focus ring replaces the waveform paint operation. | Check | — |
| <a id="cui-100"></a>CUI-100 | `6864776` | **A dragged control can lose the pointer release position.** Waveform, player, knob, fader and event track controls can miss the final movement when a move and release arrive between frames. | Check | — |
| <a id="cui-101"></a>CUI-101 | `6864776` | **A static text gradient changes direction.** A static text gradient reaches the second color near the middle and returns toward the first color. | Check | — |
| <a id="cui-102"></a>CUI-102 | `6864776` | **A disabled spotlight can still respond to the pointer.** A spotlight can draw a pointer glow inside a disabled scope. | Check | — |
| <a id="cui-103"></a>CUI-103 | `6864776` | **A still spotlight can keep requesting frames.** A beamless spotlight with reduced motion can request frames while the pointer stays still over it. | Check | — |
| <a id="cui-104"></a>CUI-104 | `6864776` | **The tab bar selection can stay at its old position after resize.** A tab bar can draw its selection indicator at the old position when the parent changes width. | Check | 2026-12-23, `480abe6`, Windows and Linux x86-64, software, reduced motion. After a resize from 800 to 320 points, the first and ninth frames differed by 6,928 pixels in the selected tab area. [The movement fix](https://github.com/yappologistic/CUI/commit/0cadc0b) still uses the previous relative position. |
| <a id="cui-105"></a>CUI-105 | `6864776` | **The dock can overflow when it first appears.** The first dock frame uses the full icon size before the layout accounts for the item count. | Check | — |
| <a id="cui-106"></a>CUI-106 | `6864776` | **Dock padding can keep requesting frames without magnification.** A compact dock can request frames while the pointer stays still over its padding, even when magnification is off. | Check | — |

## Popovers, AI and recording

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-107"></a>CUI-107 | `6864776` | **A covered widget can activate from the keyboard.** Enter or Space can activate a focused control behind an open popover. This affects prompt suggestions, status tags, aspect options, option actions, palette swatches, seed fields and the tools in gradient and step sliders. This also affects canvas controls, result cards, selection bars, toolbar buttons, voice notes and voice sessions. | Check | — |
| <a id="cui-108"></a>CUI-108 | `6864776` | **A tool call can reopen when its payload returns.** An open tool call keeps its expanded state after both payloads disappear. If a payload returns, the panel opens without input. | Check | — |
| <a id="cui-109"></a>CUI-109 | `6864776` | **A composer can send against an earlier draft.** The composer can process Enter or a Send click before it applies the same frame's edit. This can miss a new draft or send an empty one. | Check | — |
| <a id="cui-110"></a>CUI-110 | `6864776` | **A recorder can lose its height during a take.** A composer with a wrapped draft can shrink during a recording when the hidden editor's geometry expires. | Check | — |
| <a id="cui-111"></a>CUI-111 | `6864776` | **An agent plan connector can follow old row positions.** The plan draws its connector from the preceding frame's rows. The connector can stay out of place after a row wraps until another frame runs. | Check | 2026-12-23, `480abe6`, Windows and Linux x86-64, software, reduced motion. After a resize from 800 to 320 points, the first and ninth frames differed by 32 pixels on the connector at x = 25 to 26 as the first step wrapped. [The movement fix](https://github.com/yappologistic/CUI/commit/32d60d0) translates the previous rail by the first step offset. |
| <a id="cui-112"></a>CUI-112 | `6864776` | **A source card can receive focus outside the visible list.** Tab can focus a clipped card without scrolling it into view. | Check | — |
| <a id="cui-113"></a>CUI-113 | `6864776` | **A disabled recorder can consume Escape.** A focused recorder can consume Escape and propose cancel within a disabled scope. | Check | — |
| <a id="cui-114"></a>CUI-114 | `6864776` | **A source icon can cut a non-ASCII character.** The source list and citation preview use only the first byte of a domain name for its icon. | Check | — |

## Audio and guided tours

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-115"></a>CUI-115 | `6864776` | **A removed meter channel can still reset a clip.** Changing from two channels to one can retain a clip from the discarded channel. A pointer release can report a reset for this hidden clip. | Check | — |
| <a id="cui-116"></a>CUI-116 | `6864776` | **A stepped audio control can stop short of its upper bound.** End snaps to a lower step when the upper bound falls between steps. | Check | — |
| <a id="cui-117"></a>CUI-117 | `6864776` | **A mirrored level meter can place its clip light at the quiet end.** A right-to-left container mirrors the clip light while the horizontal bars still increase from left to right. | Check | — |
| <a id="cui-118"></a>CUI-118 | `6864776` | **A wheel event can reach the previous audio control after Tab.** Tab can move focus while a wheel event in the same frame still changes the knob or fader that had focus. | Check | — |
| <a id="cui-119"></a>CUI-119 | `6864776` | **A dimmed control can consume guided tour navigation keys.** A dimmed fader can retain focus. Right can then change the fader and advance the tour. | Check | — |
| <a id="cui-120"></a>CUI-120 | `6864776` | **Wheel input can scroll through the guided tour scrim.** A wheel event over the dimmed area can scroll the underlying content. | Check | — |

## Files and terminals

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-121"></a>CUI-121 | `6864776` | **A file browser can keep a listing after its options change.** Changing Hidden or MaximumEntries in the same folder can retain the old listing. A refresh can still use the previous entry limit. | Check | — |
| <a id="cui-122"></a>CUI-122 | `6864776` | **A disabled terminal can accept a shortcut.** A terminal with retained input focus can handle Ctrl+L inside a disabled scope. | Check | — |
| <a id="cui-123"></a>CUI-123 | `6864776` | **A terminal can initially wrap at the wrong width.** A newly inserted terminal can use its fallback width to wrap output after an idle frame. | Check | — |
| <a id="cui-124"></a>CUI-124 | `6864776` | **A filtered-out file can remain selected.** A browser can keep a selection after a filter excludes its row. An Open picker can still accept that path. | Check | — |
| <a id="cui-125"></a>CUI-125 | `6864776` | **A tree menu can use the pointer position after the press.** A right press and a move to another row in the same frame can open the menu for the later row. | Check | — |
| <a id="cui-126"></a>CUI-126 | `6864776` | **A terminal can ignore ANSI italic styling.** The terminal recognizes the ANSI italic command and draws the text with the regular glyphs. | Check | — |
| <a id="cui-127"></a>CUI-127 | `6864776` | **A disabled file picker can accept a browser shortcut.** F5 can refresh the file browser inside a disabled picker. | Check | — |

## Developer tools

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-128"></a>CUI-128 | `6864776` | **A disabled trace viewer can still zoom.** The trace viewer can change its visible interval in response to the wheel while disabled. | Check | — |
| <a id="cui-129"></a>CUI-129 | `6864776` | **A waterfall timing bar can miss its tooltip.** Hovering a timing bar reports the request index and can omit the timing tooltip. | Check | — |
| <a id="cui-130"></a>CUI-130 | `6864776` | **A dependency node can activate when disabled during a press.** Disabling the dependency graph during a press can leave an activation pending on release. | Check | — |
| <a id="cui-131"></a>CUI-131 | `6864776` | **A focused widget can handle keys beneath an open popup.** A focused widget can handle selection or activation keys while a popup covers it. This affects the trace viewer, network waterfall, dependency graph, commit graph, pipeline, problems panel, keymap, test explorer, stack trace, API explorer, event track and request bar. The covered request URL and composer can also accept queued text. | Check | — |
| <a id="cui-132"></a>CUI-132 | `6864776` | **A commit graph can initially use the wrong column layout.** A newly mounted narrow commit graph can draw the wide author and date columns and stay in that layout until another frame runs. | Check | — |
| <a id="cui-133"></a>CUI-133 | `6864776` | **A widget can retain its layout after resize.** The pipeline, problems panel and keymap can retain their old layout after their parent changes width. | Check | — |
| <a id="cui-134"></a>CUI-134 | `6864776` | **A query can report a change to an empty choice every frame.** A choice field with an empty first option can report a change on idle frames while the condition already has that value. | Check | — |
| <a id="cui-135"></a>CUI-135 | `6864776` | **A schedule preset can be shortened to a different schedule.** A short expression buffer can truncate a preset with several weekdays to its first weekday. | Check | — |
| <a id="cui-136"></a>CUI-136 | `6864776` | **A disabled developer widget can still accept wheel input.** The wheel can scroll a disabled diagnostic list, test explorer or blame view. | Check | — |
| <a id="cui-137"></a>CUI-137 | `6864776` | **A question mark in a URL fragment can start a query.** The URL helpers can treat a question mark inside a fragment as the query delimiter. Replacing the query can then duplicate part of the fragment. | Check | — |
| <a id="cui-138"></a>CUI-138 | `6864776` | **URL replacement can truncate a fragment or reject an exact fit.** URL replacement can truncate a fragment longer than 255 bytes. It can also reject an unescaped byte even when the result fits. | Check | — |
| <a id="cui-139"></a>CUI-139 | `6864776` | **Keyboard input can reach a hidden endpoint.** The API explorer can move the selection into a folded group. Enter can also toggle an endpoint that the current filter excludes. | Check | — |
| <a id="cui-140"></a>CUI-140 | `6864776` | **A regex match chip can omit its final character.** A match chip can omit the last character when that character uses multiple UTF-8 bytes. | Check | — |
| <a id="cui-141"></a>CUI-141 | `6864776` | **An open rollout popup can keep an obsolete anchor.** A change to the rollout percentage can replace the popup trigger while the popup stays open. Resizing can leave the popup at the old position. Removing the environment can also leave it open. | Check | — |
| <a id="cui-142"></a>CUI-142 | `6864776` | **Coverage can retain a path after the caller replaces its data.** The coverage tree caches caller-owned paths. | Check | — |
| <a id="cui-143"></a>CUI-143 | `6864776` | **Coverage hides children beyond the per-folder limit.** The coverage display includes up to 512 children per folder. The aggregate can include children beyond this display limit. | Check | — |
| <a id="cui-144"></a>CUI-144 | `6864776` | **Sorting coverage can move selection to a different file.** Sorting can keep the same selected row index after the rows change order. | Check | — |
| <a id="cui-145"></a>CUI-145 | `6864776` | **Uptime can label a historical end date as Today.** Uptime uses the last date in its tooltips and always labels the end of the axis Today. The start label counts all bars, including the end bar. | Check | — |
| <a id="cui-146"></a>CUI-146 | `6864776` | **Copying a stack trace can omit text and frames.** CUI allocates the clipboard buffer without counting the heading and message lengths. A long message can fill the buffer and leave no space for the frames. | Check | — |
| <a id="cui-147"></a>CUI-147 | `6864776` | **A replacement stack trace can retain stale expansion state.** Changing the source locations or previews while keeping the function names can retain the old expansion state. | Check | — |
| <a id="cui-148"></a>CUI-148 | `6864776` | **Enter can open a test excluded by the filter.** The test explorer can retain the selected test when a filter hides its row. Enter can then open the hidden test. | Check | — |
| <a id="cui-149"></a>CUI-149 | `6864776` | **A request bar action can lose focus when its label changes.** The request bar can retain keyboard focus on the Send button after the application switches to Cancel. A second Enter can then fail to cancel. | Check | — |

## Instruments and creative controls

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-150"></a>CUI-150 | `6864776` | **The Instruments gallery can label zero cups as 5+.** Removing the final cup leaves the CUPS readout at 5+. | Check | — |
| <a id="cui-151"></a>CUI-151 | `6864776` | **The dot-matrix chart omits series names from its readout.** The dot-matrix chart accepts a name for each series and omits the names from the readout. | Check | — |
| <a id="cui-152"></a>CUI-152 | `6864776` | **A click outside a dot chart plot can activate the chart.** Clicking the value gutter or the axis label area can report an activation with a missing sample index. | Check | — |
| <a id="cui-153"></a>CUI-153 | `6864776` | **Readout Left and Right reverse in right-to-left layout.** The readout treats physical Left and Right as logical start and end. In right-to-left layout this places the content on the opposite side. | Check | — |
| <a id="cui-154"></a>CUI-154 | `6864776` | **A scrolling dot display can stop requesting frames.** The dot display can use an obsolete width after mounting or resizing. Displays in separate anonymous containers can also share an identity. | Check | — |
| <a id="cui-155"></a>CUI-155 | `6864776` | **An explicit label interval can fail to advance the axis.** Floating-point rounding can leave an axis tick at the same position after adding the explicit interval. | Check | — |
| <a id="cui-156"></a>CUI-156 | `6864776` | **A choice can move against the arrow in RTL.** The option field moves by logical index in right-to-left layout. Left can leave the selection on the visually rightmost option. | Check | — |
| <a id="cui-157"></a>CUI-157 | `6864776` | **The focus ring can stay on the old choice for a frame.** In the aspect ratio picker, option field and palette strip, an arrow can move the selection while the old focus ring remains visible for one frame. | Check | — |
| <a id="cui-158"></a>CUI-158 | `6864776` | **Editing a ratio caption can remove keyboard focus.** The ratio slider uses both captions to compute its identity. Changing either caption can leave focus on the old identity. | Check | — |
| <a id="cui-159"></a>CUI-159 | `6864776` | **An active seed animation can ignore reduced motion.** Switching to reduced motion during a dice roll can leave the old digit animation running. | Check | — |

## Canvas, toolbars and voice

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-160"></a>CUI-160 | `6864776` | **Presence tooltips can use the wrong hover state.** A lone named avatar can show its tooltip at an unrelated pointer position. Multiple avatars can reset a hovered avatar's tooltip timer and request frames while the pointer is idle elsewhere. | Check | — |
| <a id="cui-161"></a>CUI-161 | `6864776` | **Gallery Fit can leave a moved node out of view.** The Canvas gallery calculates Fit bounds from the first and last nodes' horizontal positions and a fixed height. A node moved outside those bounds can stay outside the viewport after Fit. | Check | — |
| <a id="cui-162"></a>CUI-162 | `6864776` | **A format color palette can open without keyboard focus.** A custom palette can open without a focused swatch if it omits the current color. Enter then selects nothing. | Check | — |
| <a id="cui-163"></a>CUI-163 | `6864776` | **A disabled format bar can confirm deletion.** Disabling a format bar while its Delete confirmation is open can leave the dialog active. Enter can still confirm the action. | Check | — |
| <a id="cui-164"></a>CUI-164 | `6864776` | **A literal double hash can shorten a style caption.** The format bar style menu interprets `##` in a custom style caption as a native identity suffix. It hides the rest of the caption. | Check | — |
| <a id="cui-165"></a>CUI-165 | `6864776` | **Custom zoom presets can clamp an idle canvas.** A custom preset range can clamp an existing viewport even without input. Reset can also clamp 100 percent to that range. | Check | — |
| <a id="cui-166"></a>CUI-166 | `6864776` | **Zoom can skip closely spaced presets.** A fixed tolerance can treat two distinct zoom presets as the same value. | Check | — |
| <a id="cui-167"></a>CUI-167 | `6864776` | **Cycling a single toolbar choice reports a change.** Activating a one-choice cycle returns true even though the selected index stays the same. | Check | — |
| <a id="cui-168"></a>CUI-168 | `6864776` | **A pending toolbar choice can apply after disabling.** A radio choice made in the overflow menu can reach the owner on a later frame even if the group has since been disabled. | Check | — |
| <a id="cui-169"></a>CUI-169 | `6864776` | **A narrow format bar can hide color or style controls.** The color or style trigger can disappear at very small widths without a corresponding overflow item. | Check | — |
| <a id="cui-170"></a>CUI-170 | `6864776` | **A node can draw its old selection outline for one frame.** Pressing a node submitted later in the frame can leave the selection outline on a node already submitted. | Check | — |
| <a id="cui-171"></a>CUI-171 | `6864776` | **A voice note can exceed the available width.** A voice note enforces a minimum width of 200 logical points. It can exceed its parent or a smaller fixed width. | Check | — |
| <a id="cui-172"></a>CUI-172 | `6864776` | **A zero-duration voice note can report a seek.** Clicking a zero-duration note's waveform can report Seek with position still zero. | Check | — |
| <a id="cui-173"></a>CUI-173 | `6864776` | **A composer can cancel and send the same recording.** Escape and Enter in one recorder frame can report both Cancel and Voice Send. | Check | — |
| <a id="cui-174"></a>CUI-174 | `6864776` | **Leaving the window can discard an earlier button release.** Leaving the window after releasing a pressed button can discard the click when both events reach the same frame. The leave event clears the pointer hit before the button evaluates the pending release. The voice note's Play button reproduces the issue with native input calls. | Fixed | 2026-12-28, Windows and Linux x86-64, `f6e58e6`. [a14d360](https://github.com/yappologistic/CUI/commit/a14d360). The button test sends release and pointer leave before the next frame and verifies the click for both a tap and a held press. |
| <a id="cui-175"></a>CUI-175 | `6864776` | **A compact status item can show its native ID in the tooltip.** A compact status bar can replace an item's caption with its icon. Its automatically generated tooltip can include the caption's `###` identity suffix. | Check | — |

## Fonts, numeric limits and builds

| ID | Revision | Symptom and conditions | Status | Issue, PR or evidence |
| --- | --- | --- | --- | --- |
| <a id="cui-177"></a>CUI-177 | `6864776` | **The emoji picker filters by the neutral skin tone.** `cui_emoji_picker_ex` checks the neutral glyph when it builds the list. The picker hides an emoji if the font lacks the neutral glyph, even if the font supports the selected skin tone. In Segoe UI Emoji on Windows, searching for `woman astronaut` with the medium skin tone reproduces the issue. The same search succeeds with Noto Color Emoji on Linux. | Check | — |
| <a id="cui-178"></a>CUI-178 | `40a53ba` | **Axes near the float limit never end.** Line and bar charts with three samples of `3e38` do not return from the frame. `2.5e38` still draws. Values from `-3e38` to `3e38` produce only non-finite vertices, because the span exceeds the float range. The axis bounds or the span reach the float limit and the tick loop cannot end. | Check | — |
| <a id="cui-179"></a>CUI-179 | `5f1f2f0` | **MSVC rejects the static table column initializer in `tests/test_main.c` with C2099.** `CUI_PX(80)` expands to a compound literal. | Fixed | 2026-12-16, [#192](https://github.com/yappologistic/CUI/pull/192), upstream `bb27568`. The array has automatic storage. On Windows x64, MSVC Debug built and ran `cui_tests` and `cui_cpp_compat` on `bb7793b` successfully. |
| <a id="cui-183"></a>CUI-183 | `bb7793b` | **The shared build cannot link `cui_tests`.** `test_pretty_wrap` calls `cui__text_wrap`, which the shared library does not export. | Check | 2026-12-23, Linux x86-64, GCC Debug. `CUI_BUILD_SHARED=ON` still fails to link [the test](https://github.com/yappologistic/CUI/blob/480abe6/tests/test_main.c#L7712) on `480abe6`. [PR #232](https://github.com/yappologistic/CUI/pull/232) covers `cui_cpp_compat` with the app disabled. |
