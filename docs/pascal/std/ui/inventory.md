# Native widget inventory

This inventory covers every public constructor of [desktop View](../../../../src/fpas/std/ui/gui/views.fpas)
and [terminal View](../../../../src/fpas/std/ui/tui/views.fpas). Each linked name opens its example.
See the [behavior matrix](behavior.md) for test cases and terminal decisions.
Layout and identity nodes appear here too. They do not all draw controls.

- **Linked name** means the host exposes that constructor to FPAS applications.
- **Compose** means the application implements this behavior with other nodes and model state.
- **Omit** leaves a desktop interaction or an application-specific workflow out of the terminal controls.

Use the [terminal view helpers](tui/compositions.md) for lists, tables, panels, status bars and cell plots.
Use the [terminal editor](tui/editor.md) to move the caret, select text and edit one or more lines.
These helpers work with the six terminal constructors.

The [CUI snapshot](../../../../third-party/cui/UPSTREAM.md) supplies the desktop backend.
An exported C function, a private binding or a heading alone does not establish a public widget.

## Input and display

| Task | Desktop | Terminal |
| --- | --- | --- |
| Command | [Button](gui/widgets/button.md) | [Button](tui/widgets/button.md) |
| Variants and sizes | [StyledButton](gui/widgets/styledbutton.md) | Omit · A labeled button covers the action without size or style variants |
| Joined controls | [ButtonGroup](gui/widgets/buttongroup.md) | Compose · Place related buttons in a row |
| Clipboard | [CopyButton](gui/widgets/copybutton.md) | Omit · A remote terminal can use a different clipboard |
| Sustained press | [HoldButton](gui/widgets/holdbutton.md) | Compose · Ask for confirmation to avoid accidental key repeats |
| Action menu | [Menu](gui/widgets/menu.md) | Compose · Choose a command with the arrow keys and Enter |
| Modal actions | [StyledDialog](gui/widgets/styleddialog.md) | Compose · Show a short prompt |
| Dialog buttons | [DialogFooter](gui/widgets/dialogfooter.md) | Compose · Offer Cancel and Reset with focus on Cancel |
| Icon action | [IconButton](gui/widgets/iconbutton.md) | Omit · Use a labeled button |
| Independent option | [Checkbox](gui/widgets/checkbox.md) | Compose · Show a check mark and toggle it with Space |
| On or off | [Switch](gui/widgets/switch.md) | Omit · Use the same checkbox for all binary choices |
| Show a checkbox or switch with optional help text | [CheckRow](gui/widgets/checkrow.md) | Compose · Pair the checkbox with a label |
| Select Item in a group that shares Selected | [Radio](gui/widgets/radio.md) | Compose · Move between exclusive options with the arrow keys |
| Choose a zero-based index from Items | [RadioCards](gui/widgets/radiocards.md) | Omit · A radio group needs less space |
| Show the label and current value above a slider | [ValueSlider](gui/widgets/valueslider.md) | Omit · Use a labeled number field |
| Move the two handles of an interval within the bounds | [RangeSlider](gui/widgets/rangeslider.md) | Omit · Two drag targets need precise pointing |
| Toggle a labeled chip | [Chip](gui/widgets/chip.md) | Omit · Use a checklist for multiple choices |
| Choose a star or clear the current rating | [Rating](gui/widgets/rating.md) | Omit · The terminal has no star targets |
| Continuous value | [Slider](gui/widgets/slider.md) | Omit · Enter a number directly for precise control |
| One-line editor | [TextInput](gui/widgets/textinput.md) | Compose · Move, select and replace whole graphemes on one line |
| Multiline editor | [TextArea](gui/widgets/textarea.md) | Compose · Insert line breaks and move between lines |
| Search editor | [SearchInput](gui/widgets/searchinput.md) | Compose · Filter a list as the query changes |
| Labeled editor | [Field](gui/widgets/field.md) | Compose · Show a label, the caret and the visible selection |
| Topic list | [TagInput](gui/widgets/taginput.md) | Omit · Token rules belong to the application |
| Verification boxes | [CodeInput](gui/widgets/codeinput.md) | Omit · Use a single field for a code |
| Password meter | [PasswordStrength](gui/widgets/passwordstrength.md) | Omit · The terminal editor displays its input |
| List and filter | [Select](gui/widgets/select.md) | Compose · Filter the list, move with the arrow keys and choose with Enter |
| Plan work and events | [Planning](gui/widgets/planning.md) | Omit · Scheduling rules belong to the application |
| Inspect chart data | [Visualization](gui/widgets/visualization.md) | Compose · Inspect daily values with bars, a sparkline and shaded cells |
| Compose a message and inspect an answer | [Ai](gui/widgets/ai.md) | Omit · Conversation state and model actions belong to the application |
| Build editor and docking controls | [Desktop](gui/widgets/desktop.md) | Omit · Docking and window commands require a desktop host. |
| Set image options and edit palettes | [Creative](gui/widgets/creative.md) | Omit · Image editing needs a pixel preview |
| Plot measurements and edit event times | [Instrument](gui/widgets/instrument.md) | Omit · Measurement scales and event editing depend on the application |
| Inspect diagnostics, edit filters and explore shortcuts | [Developer](gui/widgets/developer.md) | Omit · Each tool defines its own data and commands |
| Choose paths and move project rows | [Files](gui/widgets/files.md) | Compose · Read a directory in a background job and choose a file or folder |
| Adjust mixer levels and inspect peaks | [Audio](gui/widgets/audio.md) | Omit · Mixer controls need an audio source |
| Control playback and quick settings | [Motion](gui/widgets/motion.md) | Omit · Decorative animation requires repeated redraws |
| Show conversations and media | [Social](gui/widgets/social.md) | Omit · Conversations and reactions depend on the application |
| Show source code | [CodeBlock](gui/widgets/codeblock.md) | Omit · Use text for source lines |
| Inspect a JSON tree | [JsonView](gui/widgets/jsonview.md) | Omit · The application can map parsed data to a tree |
| Collect search text and filters | [FilterBar](gui/widgets/filterbar.md) | Compose · Edit a filter to narrow the visible rows by name or team |
| Sort and select virtual rows | [DataGrid](gui/widgets/datagrid.md) | Compose · Build the visible rows and track selection by record ID |
| Edit a grid cell | [GridEdit](gui/widgets/gridedit.md) | Compose · Edit a name in place and cancel with Escape |
| Expand a folder in a table | [TreeCell](gui/widgets/treecell.md) | Compose · Indent children and toggle the current folder with Enter |
| Navigate a document | [Toc](gui/widgets/toc.md) | Omit · Section navigation belongs to the document reader |
| Mark a heading | [TocAnchor](gui/widgets/tocanchor.md) | Omit · The reader tracks its current section |
| Show an announcement | [Banner](gui/widgets/banner.md) | Omit · Use one dismissible warning |
| Activate a text link | [Link](gui/widgets/link.md) | [Link](tui/widgets/link.md) |
| Inspect the previous control | [HoverCard](gui/widgets/hovercard.md) | Omit · Keyboard focus cannot supply a pointer hover |
| Confirm an anchored action | [ConfirmPopover](gui/widgets/confirmpopover.md) | Omit · Use a confirmation dialog with focus on Cancel |
| Expand a text excerpt | [ExpandableText](gui/widgets/expandabletext.md) | Omit · Wrap the text at the available width |
| Expand a card | [ExpandableCard](gui/widgets/expandablecard.md) | Omit · Use a tree for expandable content |
| Count down from a duration | [Countdown](gui/widgets/countdown.md) | Omit · A ticking clock requires periodic redraws |
| Complete onboarding steps | [Checklist](gui/widgets/checklist.md) | Omit · The application tracks task completion |
| Reveal covered content | [Veil](gui/widgets/veil.md) | Omit · The terminal has no cover layer |
| Display raw RGBA pixels or an encoded image | [Image](gui/widgets/image.md) | Omit · The terminal host has no RGBA image surface |
| Accept files | [Dropzone](gui/widgets/dropzone.md) | Omit · Desktop file drops require a graphical surface |
| Replace a profile photo | [AvatarUpload](gui/widgets/avatarupload.md) | Omit · Image preview requires a graphical surface |
| Draw freehand strokes | [SignaturePad](gui/widgets/signaturepad.md) | Omit · Freehand input requires a graphical surface |
| Choose several items with chips and checkboxes | [MultiSelect](gui/widgets/multiselect.md) | Compose · Filter choices, toggle with Space and save the set with Enter |
| Choose an inclusive date range in a popup | [DateRangePicker](gui/widgets/daterangepicker.md) | Omit · The application validates date ranges |
| Select dates in an inline calendar | [RangeCalendar](gui/widgets/rangecalendar.md) | Omit · The range grid needs several rows |
| Choose hours and minutes in a popup | [TimePicker](gui/widgets/timepicker.md) | Omit · The application parses time values |
| Select an item on a wheel | [WheelPicker](gui/widgets/wheelpicker.md) | Omit · Use a searchable list for long sets of choices |
| Set hours and minutes on a clock face | [TimeDial](gui/widgets/timedial.md) | Omit · A clock face requires angular positioning |
| Measure a value on a graduated scale | [RulerSlider](gui/widgets/rulerslider.md) | Omit · Enter the measurement directly in a number field |
| Filter a distribution with two handles | [HistogramSlider](gui/widgets/histogramslider.md) | Omit · Two handles and a distribution plot need precise pointing |
| Calendar popup | [DatePicker](gui/widgets/datepicker.md) | Omit · A calendar grid consumes several rows |
| Bounded number | [NumberInput](gui/widgets/numberinput.md) | Compose · Type a bounded integer or step by one or ten with the arrow keys |
| Color popup | [ColorPicker](gui/widgets/colorpicker.md) | Omit · The color surface requires pointer coordinates |
| Plain text | [Text](gui/widgets/text.md) | [Text](tui/widgets/text.md) |
| Styled label | [StyledText](gui/widgets/styledtext.md) | [Text](tui/widgets/text.md) with Style |
| Heading | [Heading](gui/widgets/heading.md) | Compose · colored text |
| Status badge | [Badge](gui/widgets/badge.md) | Omit · Use a short status label |

## Navigation and overlays

| Task | Desktop | Terminal |
| --- | --- | --- |
| Window caption | [TitleBar](gui/widgets/titlebar.md) · custom frame on Windows | Omit · The terminal owns its window |
| Tab strip | [Tabs](gui/widgets/tabs.md) | Compose · Mark the active tab independently of keyboard focus |
| Icon tabs | [PillTabs](gui/widgets/pilltabs.md) | Omit · Use one tab style with a visible selection marker |
| Ancestor links | [Breadcrumb](gui/widgets/breadcrumb.md) | Omit · Use Backspace to reach a parent directory |
| Page selection | [Pagination](gui/widgets/pagination.md) | Omit · Page Up and Page Down move through lists directly |
| Display a notice with an optional dismiss button | [Alert](gui/widgets/alert.md) | Compose · Dismiss or restore a warning with a link |
| Show how much work is complete | [Progress](gui/widgets/progress.md) | Compose · Show a bar and a percentage |
| Compare usage with a limit | [Meter](gui/widgets/meter.md) | Compose · Show the current count and capacity beside a bar |
| Indicate work in progress | [Spinner](gui/widgets/spinner.md) | Compose · Advance one glyph on each progress message |
| Reserve space while content loads | [Skeleton](gui/widgets/skeleton.md) | Omit · Show a loading message |
| Synchronize loading placeholders | [SkeletonGroup](gui/widgets/skeletongroup.md) | Omit · One job indicator covers the whole operation |
| Show the state of a job | [StatusSpinner](gui/widgets/statusspinner.md) | Compose · Combine the activity glyph with the job state and count |
| Show an event in an activity list | [TimelineItem](gui/widgets/timelineitem.md) | Omit · The application controls the event log |
| Display a goal as a circular percentage | [ProgressRing](gui/widgets/progressring.md) | Omit · Use the percentage on the progress bar |
| Label a state with a semantic color | [StyledBadge](gui/widgets/styledbadge.md) | Compose · Emphasize a status label with a cell style |
| Display initials and presence | [Avatar](gui/widgets/avatar.md) | Omit · Text identifies the user |
| Show a team in a row of avatars | [AvatarGroup](gui/widgets/avatargroup.md) | Omit · Overlapping portraits need graphical layout |
| Offer an action when a collection is empty | [EmptyState](gui/widgets/emptystate.md) | Compose · Show an empty result and keep the search field available |
| Edit text in place | [InlineEdit](gui/widgets/inlineedit.md) | Compose · Use Enter to commit the draft or Escape to cancel |
| Adjust a number by dragging | [Scrub](gui/widgets/scrub.md) | Omit · The number field already supports step keys |
| Edit a currency amount | [MoneyInput](gui/widgets/moneyinput.md) | Omit · Currency formatting belongs to the application |
| Record a keyboard shortcut | [ShortcutRecorder](gui/widgets/shortcutrecorder.md) | Omit · The terminal can intercept keys before they reach the host |
| Search and select an emoji | [EmojiPicker](gui/widgets/emojipicker.md) | Omit · Emoji widths vary between terminals |
| Choose a primary or related command | [SplitButton](gui/widgets/splitbutton.md) | Omit · Use a button and a separate menu |
| Toggle text styles or select alignment | [ToggleGroup](gui/widgets/togglegroup.md) | Omit · Use a radio group or a checklist |
| Confirm a destructive action | [ConfirmButton](gui/widgets/confirmbutton.md) | Compose · Open a confirmation dialog before resetting a value |
| Show the result of a command | [StatusButton](gui/widgets/statusbutton.md) | Compose · Show the result below the command buttons |
| Toggle reactions and counts | [Reactions](gui/widgets/reactions.md) | Omit · The application defines reactions and counts |
| Select light, dark or system mode | [ThemeSwitcher](gui/widgets/themeswitcher.md) | Omit · The terminal host has no system theme selector |
| Switch between light and dark | [ThemeToggle](gui/widgets/themetoggle.md) | Compose · Switch between light and dark cell colors |
| Open an account menu | [UserMenu](gui/widgets/usermenu.md) | Omit · Account commands belong to the application |
| Reveal row commands with a drag | [SwipeItem](gui/widgets/swipeitem.md) | Omit · Swipe gestures require pointer movement |
| Expand a group of creation commands | [SpeedDial](gui/widgets/speeddial.md) | Omit · A command menu keeps actions reachable by keyboard |
| Inspect a line or filled area | [LineChart](gui/widgets/linechart.md) | Compose · Show one sparkline and its peak |
| Compare grouped or stacked bars | [BarChart](gui/widgets/barchart.md) | Compose · Compare labeled horizontal bars on the same scale |
| Read the shares of a total | [DonutChart](gui/widgets/donutchart.md) | Omit · Circular sectors need a graphical surface |
| Inspect used and free space | [PatternMeter](gui/widgets/patternmeter.md) | Omit · Use a bar and a numeric readout |
| Read a fraction as a percentage | [Gauge](gui/widgets/gauge.md) | Omit · Use a percentage for an exact reading |
| Sort columns and select a row | [Table](gui/widgets/table.md) | Compose · Sort columns and mark the selected rows |
| Expand a tree branch | [TreeNode](gui/widgets/treenode.md) | Compose · Expand or collapse the current branch with Enter |
| Choose a file in a tree | [TreeLeaf](gui/widgets/treeleaf.md) | Compose · Open the selected leaf to read its path |
| Show a list row with a time and selection | [StyledListItem](gui/widgets/styledlistitem.md) | Compose · Mark the current row and show details beside the list |
| Reorder items by dragging | [ReorderList](gui/widgets/reorderlist.md) | Omit · Drag handles require a pointer |
| Expand an answer | [Accordion](gui/widgets/accordion.md) | Omit · A tree already supports expanding a branch |
| Build only the rows near the viewport | [VirtualList](gui/widgets/virtuallist.md) | Compose · Build only the rows in the current window |
| Progress through steps | [Stepper](gui/widgets/stepper.md) | Omit · The application decides how a task advances |
| Segment selector | [Segmented](gui/widgets/segmented.md) | Omit · Use radio options for values and tabs for pages |
| Sidebar group | [NavSection](gui/widgets/navsection.md) | Compose · heading |
| Destination | [NavItem](gui/widgets/navitem.md) | Compose · Mark the active destination with a menu link |
| Theme and accent | [Appearance](gui/widgets/appearance.md) | Compose · cell styles |
| Accent selector | [AccentSwatch](gui/widgets/accentswatch.md) | Compose · Cycle the accent with a labeled button |
| Confirmation | [Dialog](gui/widgets/dialog.md) | Compose · Replace the page and restore focus to the trigger on close |
| Edge panel | [Sheet](gui/widgets/sheet.md) | Omit · A dialog can take the full width of the terminal |
| Anchored filters | [Popover](gui/widgets/popover.md) | Omit · Use a field in the current view for filters |
| Secondary click | [ContextMenu](gui/widgets/contextmenu.md) | Omit · A secondary click requires a pointer |
| Decorative glyph | [Icon](gui/widgets/icon.md) | Omit · Use readable labels |
| Activity row | [ListItem](gui/widgets/listitem.md) | Compose · Use arrows to highlight a row and Enter to open it |
| Search commands | [CommandPalette](gui/widgets/commandpalette.md) | Compose · Filter page names and open a match with Enter |

## Composition and layout

| Task | Desktop | Terminal |
| --- | --- | --- |
| Horizontal stack | [Row](gui/widgets/row.md) | [Row](tui/widgets/row.md) |
| Vertical stack | [Column](gui/widgets/column.md) | [Column](tui/widgets/column.md) |
| Single child | [Box](gui/widgets/box.md) | [Box](tui/widgets/box.md) |
| Configurable layout | [Container](gui/widgets/container.md) | [Box](tui/widgets/box.md) and Flow |
| Vertical viewport | [Scroll](gui/widgets/scroll.md) | Compose · Move the cursor by row or page and pass the visible rows to ScrollPanel |
| Configurable viewport | [ScrollArea](gui/widgets/scrollarea.md) | Omit · The application controls the visible range of a list |
| Titled group | [Card](gui/widgets/card.md) | Omit · Use a titled panel to group related fields |
| Configurable card | [CardSurface](gui/widgets/cardsurface.md) | Omit · Surface options need pixel geometry |
| Resizable panes | [Split](gui/widgets/split.md) | Omit · Reflow panes when the terminal width changes |
| Flexible space | [Spacer](gui/widgets/spacer.md) | [Box](tui/widgets/box.md) with Grow |
| Fixed space | [Gap](gui/widgets/gap.md) | Flow.Gap |
| Rule | [Separator](gui/widgets/separator.md) | Compose · line glyphs |
| ID prefix | [Scope](gui/widgets/scope.md) | Omit · The application supplies unique IDs |
| Absent content | [Empty](gui/widgets/empty.md) | Omit · Leave the child out of the list |
| Siblings without a container | [Group](gui/widgets/group.md) | Omit · Append siblings to the parent list |
| Width breakpoint | [Responsive](gui/widgets/responsive.md) | Compose · terminal dimensions |

## CUI coverage

Use the [vendored header](../../../../third-party/cui/upstream/cui.h) to check signatures and options.
The [core bindings](../../../../src/fpas/std/ui/gui/cui/bindings.fpas) and
[navigation bindings](../../../../src/fpas/std/ui/gui/navigation/native.fpas) expose a subset to the renderer.
The public views above define which options an application can use.

| Desktop family | Native entry points | Public boundary |
| --- | --- | --- |
| Selection | `cui_radio_ex`, `cui_radio_cards_ex`, `cui_range_slider`, `cui_chip_ex`, `cui_rating` | [Selection](gui/selection.md) uses individual radio rows with shared state. |
| Actions and choices | `cui_button_ex`, `cui_checkbox_ex`, `cui_switch_ex`, `cui_slider_ex` | Button exposes Enabled. StyledButton exposes variants, glyphs, sizes and states. |
| Button actions | `cui_button_group_begin`, `cui_copy_button`, `cui_hold_button_ex`, `cui_menu_begin` | CUI owns the clipboard operation, hold progress and menu focus. |
| Editors | `cui_input_ex`, `cui_search_ex`, `cui_textarea_ex` | FPAS owns buffers and delivers changed strings. |
| [Smart inputs](gui/inputs.md#smart-inputs) | `cui_inline_edit_ex`, `cui_scrub_ex`, `cui_money_input_ex`, `cui_shortcut_recorder_ex`, `cui_emoji_picker_ex` | Inline edits send committed text. The model stores numbers, shortcuts, emoji history and tone. |
| [Tags and codes](gui/inputs.md) | `cui_tag_input_ex`, `cui_otp_input`, `cui_password_strength` | The model owns committed tags, partial codes and the meter input. |
| [Planning](gui/planning.md) | `cui_kanban_begin`, `cui_week_calendar_ex`, `cui_gantt_ex`, `cui_month_calendar_ex` | Store card moves, event and task edits and the selected date. |
| [More charts](gui/visualization.md) | `cui_heatmap_ex`, `cui_calendar_heatmap_ex`, `cui_treemap_ex`, `cui_radar_chart_ex`, `cui_funnel_ex`, `cui_split_bar_ex`, `cui_waffle_ex`, `cui_sankey_ex`, `cui_bar_list_ex`, `cui_activity_rings_ex`, `cui_scatter_chart_ex`, `cui_radial_gauge_ex`, `cui_candlestick_ex` | Compare values and inspect a price history. |
| [AI](gui/ai.md) | `cui_reasoning_begin`, `cui_reasoning_end`, `cui_tool_call_ex`, `cui_agent_plan_ex`, `cui_agent_status_ex`, `cui_source_list`, `cui_citation`, `cui_context_meter_ex`, `cui_response_actions_ex`, `cui_prompt_suggestions_ex`, `cui_chat_composer_ex` | Compose a message and inspect an answer. |
| [Files](gui/files.md) | `cui_file_browser_ex`, `cui_file_picker_ex`, `cui_tree_table_begin_ex`, `cui_terminal_ex` | Browse local folders, pick paths, move rows and enter commands. |
| [Audio](gui/audio.md) | `cui_knob_ex`, `cui_fader_ex`, `cui_level_meter_ex`, `cui_tour_ex` | Adjust mixer levels and inspect peaks. |
| [Motion](gui/motion.md) | `cui_shimmer_text_ex`, `cui_typewriter_ex`, `cui_text_reveal_ex`, `cui_word_rotate_ex`, `cui_gradient_text_ex`, `cui_spotlight_begin`, `cui_loader_ex`, `cui_dock_begin`, `cui_control_tile_ex`, `cui_now_playing_ex`, `cui_waveform_ex`, `cui_tab_bar_ex` | Animate text, show progress and operate media controls. |
| [Chat and presence](gui/social.md) | `cui_chat_divider`, `cui_chat_message_ex`, `cui_typing_indicator`, `cui_comment_ex`, `cui_presence` | Store the proposed reaction. |
| [Figures and cards](gui/social.md) | `cui_counter_ex`, `cui_ticker_ex`, `cui_carousel_begin`, `cui_card_stack_begin` | Supply child views and keep the active index. |
| [Image tools](gui/social.md) | `cui_image_viewer_ex`, `cui_cropper_ex`, `cui_image_compare_ex` | Reuse a scoped image and store the camera, crop and divider. |
| [Code](gui/code.md) | `cui_code_block_ex`, `cui_json_view_ex`, `cui_json_view_selected_path`, `cui_json_view_selected_value` | Keep one inspection per document. |
| [Data grid](gui/grid.md) | `cui_filter_bar`, `cui_data_grid_begin_ex`, `cui_data_grid_row`, `cui_data_grid_cell`, `cui_data_grid_edit`, `cui_data_grid_end`, `cui_tree_cell` | Build visible rows only. Store the order and selection in the model. |
| [Reader](gui/reader.md) | `cui_toc`, `cui_toc_anchor` | CUI tracks heading positions and scrolls the document. The model stores the active index. |
| [Disclosure](gui/disclosure.md) | `cui_banner_ex`, `cui_link`, `cui_hover_card_begin`, `cui_confirm_popover_ex`, `cui_expandable_text_ex`, `cui_expandable_card_begin` | CUI keeps popup and excerpt state. The model stores visibility and confirmation. |
| [Timers and covers](gui/disclosure.md) | `cui_countdown_ex`, `cui_checklist_ex`, `cui_veil_begin_ex`, `cui_image_create`, `cui_image_ex` | The model stores completion and reveal flags. The window retains start times and images. |
| [Capture](gui/capture.md) | `cui_dropzone_ex`, `cui_avatar_upload`, `cui_signature_pad_ex`, `cui_signature_points` | Handlers receive file actions or a copy of the strokes. |
| [Range and time pickers](gui/pickers.md) | `cui_multi_select_ex`, `cui_date_range_picker_ex`, `cui_range_calendar`, `cui_time_picker_ex`, `cui_wheel_picker_ex`, `cui_time_dial` | The model owns flags, dates, time and indices. |
| [Scales](gui/pickers.md) | `cui_ruler_slider_ex`, `cui_histogram_slider_ex` | The model receives a number or interval. |
| Pickers | `cui_select_ex`, `cui_date_picker_ex`, `cui_number_ex`, `cui_color_picker` | Handlers receive the proposed index, date, number or color. |
| Layout | `cui_card_begin`, `cui_scroll_begin`, `cui_split_begin` | The renderer pairs begin and end calls. See [layout options](gui/layout.md). |
| Page controls | `cui_breadcrumb`, `cui_pagination`, `cui_stepper` | The stepper only displays progress. |
| Navigation | `cui_tabs_ex`, `cui_nav_item_ex`, `cui_segmented_ex` | Selection comes from the model. |
| Popup controls | `cui_popover_begin`, `cui_context_menu_begin` | CUI owns popup state. The preceding widget supplies the anchor. |
| Overlays | `cui_dialog_begin`, `cui_sheet_begin`, `cui_command_palette` | The model supplies open state and handles dismissal. |
| [Feedback](gui/feedback.md) | `cui_alert_ex`, `cui_progress_ex`, `cui_status_spinner_ex`, `cui_empty_state_ex` | The model owns job status and removes dismissed alerts. |
| [Data display](gui/data.md) | `cui_table_begin_ex`, `cui_tree_begin`, `cui_reorder_begin`, `cui_accordion_begin`, `cui_virtual_list_begin` | Store the selected record, open branches and order in the model. |
| [Metric cards](gui/visualization.md#metric-cards) | `cui_metric_ex` | Show a value, change and sparkline in a dashboard. |
| [Voice](gui/voice.md) | `cui_voice_wave_ex`, `cui_voice_note_ex`, `cui_voice_session_ex` | Use `Audio` for speech levels, playback and calls. |
| [Canvas](gui/canvas.md) | `cui_toolbar_begin`, `cui_format_bar_ex`, `cui_node_editor_begin_ex`, `cui_board_begin_ex`, `cui_canvas_controls_ex`, `cui_result_card_ex`, `cui_selection_bar_ex` | Use `Creative` with `Item.Canvas`. The freeform editors need precise pointing on the desktop. |
| Accent | `cui_canvas`, `cui_draw_circle`, `cui_tooltip` | AccentSwatch uses a private canvas. There is no general canvas view. |

The following desktop families use a smaller set of terminal controls.

| Area | CUI examples | Terminal decision |
| --- | --- | --- |
| [Extended actions](gui/actions.md) | `cui_split_button_ex`, `cui_toggle_group_ex`, `cui_confirm_button_ex`, `cui_status_button_ex`, `cui_reactions`, `cui_theme_switcher`, `cui_theme_toggle`, `cui_user_menu_begin`, `cui_swipe_item_begin`, `cui_speed_dial_ex` | Use buttons, menus, keyboard shortcuts and confirmation prompts. |
| [Charts](gui/charts.md) | `cui_line_chart_ex`, `cui_bar_chart_ex`, `cui_donut_chart_ex`, `cui_pattern_meter_ex`, `cui_gauge` | Pair each terminal plot with a numeric value. |

## Choose a terminal adaptation

Start from the user task. At 80 × 25 cells, verify that a keyboard user can find the action, reach it, complete it and read the result.
Prefer text, direct keys and visible focus. An exact number can replace a pointer-driven slider when precision matters.
Omit hover previews, drag gestures or other desktop features that do not improve that workflow.
Keep a task desktop-only if it needs precise pointing or a large canvas.
A supported terminal workflow can have fewer options than its desktop counterpart.

[UI handbook](README.md) · [Desktop](gui/README.md) · [Terminal](tui/README.md)
