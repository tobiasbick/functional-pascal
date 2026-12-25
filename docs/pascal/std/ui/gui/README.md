# Desktop handbook

[Build a first window](first-app.md) with `Std.Ui.Gui`. The app supplies a model, an update and a view.
Use [desktop tests](testing.md) to check a control without opening a window.
The host draws the view with CUI. It dispatches widget messages after drawing the frame.
Choose a [window renderer](renderers.md) or generate images with [OpenGL fragment shaders](opengl.md).

![Workspace with input fields, a split divider and preferences](images/controls.png)

## Example context

The widget pages use [checked body fragments](../../../program-structure/build/documentation-examples.md).
Import `Std.Ui.Gui.Views` as `Views`, `Std.Ui.Gui.Layout` as `Layout` and `Std.Ui.Gui.Inputs` as `Inputs`.
Import `Std.Ui.Gui.Navigation` as `Nav` and `Std.Ui.Gui.Icons` as `Icons`.
Import `Std.Ui.Gui.Capture` as `Cap` for [file drops and signatures](capture.md).
Import `Std.Ui.Gui.Pickers` as `P` for [pickers](pickers.md).
Import `Std.Ui.Gui.Actions` as `A` for [actions](actions.md).
Import `Std.Ui.Gui.Charts` as `Charts` for [charts](charts.md) and [more charts](visualization.md).
Import `Std.Ui.Gui.Data` as `D` for [data display](data.md).
Import `Std.Ui.Gui.Ai` as `AI` for [conversation controls](ai.md).
Import `Std.Ui.Gui.Canvas` as `Board` for [canvas editors and bars](canvas.md).
Import `Std.Ui.Gui.Creative` as `Art` for [creative controls](widgets/creative.md).
Import `Std.Ui.Gui.Instruments` as `Ins` for [instruments](widgets/instrument.md).
Import `Std.Ui.Gui.Developer` as `Dev` for [developer tools](developer.md).
Import `Std.Ui.Gui.Files` as `Files` for [file controls](files.md).
Import `Std.Ui.Gui.Audio` as `Au` for [mixer controls](audio.md) and [voice](voice.md).
Import `Std.Ui.Gui.Motion` as `Mo` for [effects and media controls](motion.md).
Import `Std.Ui.Gui.Planning` as `Plan` for [boards and calendars](planning.md).
Import `Std.Ui.Gui.Social` as `Social` for [conversation and media](social.md).
Import `Std.Ui.Gui.Code` as `Code` for [code and JSON](code.md).
Import `Std.Ui.Gui.Grid` as `G` for [data grids](grid.md).
Import `Std.Ui.Gui.Disclosure` as `X` for [disclosure controls](disclosure.md).
Import `Std.Ui.Gui.Feedback` as `F` for [feedback controls](feedback.md).
Import `Std.Ui.Gui.Selection` as `Selection` for [selection controls](selection.md).
The test declares `type View = Views.View of string;`. Return `Sample` from a view function that sends string messages.
For an application with a message enum, translate each action or proposed value into the corresponding case.

Use stable, nonempty IDs without slashes. Separate repeated IDs with [Scope](widgets/scope.md).
Keep values in the model. The host can redraw during live resize without dispatching messages.

## Find a view

| Task | Reference |
| --- | --- |
| Draw a Windows caption | [TitleBar](widgets/titlebar.md) |
| Trigger an action | [Button](widgets/button.md) · [IconButton](widgets/iconbutton.md) |
| Style and join buttons | [StyledButton](widgets/styledbutton.md) · [ButtonGroup](widgets/buttongroup.md) |
| Copy or confirm | [CopyButton](widgets/copybutton.md) · [HoldButton](widgets/holdbutton.md) |
| Choose a command | [Menu](widgets/menu.md) · [ContextMenu](widgets/contextmenu.md) |
| Anchor a filter panel | [Popover](widgets/popover.md) |
| Display an icon | [Icon](widgets/icon.md) |
| Select an activity | [ListItem](widgets/listitem.md) |
| Confirm a command | [StyledDialog](widgets/styleddialog.md) · [DialogFooter](widgets/dialogfooter.md) |
| Show a checkbox or switch with optional help text | [CheckRow](widgets/checkrow.md) |
| Select Item in a group that shares Selected | [Radio](widgets/radio.md) |
| Choose a zero-based index from Items | [RadioCards](widgets/radiocards.md) |
| Show the label and current value above a slider | [ValueSlider](widgets/valueslider.md) |
| Move the two handles of an interval within the bounds | [RangeSlider](widgets/rangeslider.md) |
| Toggle a labeled chip | [Chip](widgets/chip.md) |
| Choose a star or clear the current rating | [Rating](widgets/rating.md) |
| Edit text | [TextInput](widgets/textinput.md) · [SearchInput](widgets/searchinput.md) · [TextArea](widgets/textarea.md) |
| Add labels and validation | [Field](widgets/field.md) · [Input options](inputs.md) |
| Edit tags and codes | [TagInput](widgets/taginput.md) · [CodeInput](widgets/codeinput.md) · [PasswordStrength](widgets/passwordstrength.md) |
| Plan work and events | [Planning](widgets/planning.md) |
| Inspect chart data | [Visualization](widgets/visualization.md) |
| Compose a message and inspect an answer | [Ai](widgets/ai.md) |
| Compose an editor and dock panels | [Desktop](widgets/desktop.md) |
| Inspect profiles and edit curves, gradients and timelines | [Editing tools](editors.md) |
| Choose image settings and edit a palette | [Creative](widgets/creative.md) |
| Plot samples and edit event times | [Instrument](widgets/instrument.md) |
| Inspect developer data and edit a query or schedule | [Developer](widgets/developer.md) |
| Choose a path, move project rows and enter commands | [Files](widgets/files.md) |
| Adjust mixer levels and inspect peaks | [Audio](widgets/audio.md) |
| Control playback and quick settings | [Motion](widgets/motion.md) |
| Show conversations and media | [Social](widgets/social.md) |
| Show source code | [CodeBlock](widgets/codeblock.md) |
| Inspect a JSON tree | [JsonView](widgets/jsonview.md) |
| Collect search text and filters | [FilterBar](widgets/filterbar.md) |
| Sort and select virtual rows | [DataGrid](widgets/datagrid.md) |
| Edit a grid cell | [GridEdit](widgets/gridedit.md) |
| Expand a folder in a table | [TreeCell](widgets/treecell.md) |
| Navigate a document | [Toc](widgets/toc.md) |
| Mark a heading | [TocAnchor](widgets/tocanchor.md) |
| Show an announcement | [Banner](widgets/banner.md) |
| Activate a text link | [Link](widgets/link.md) |
| Inspect the previous control | [HoverCard](widgets/hovercard.md) |
| Confirm an anchored action | [ConfirmPopover](widgets/confirmpopover.md) |
| Expand a text excerpt | [ExpandableText](widgets/expandabletext.md) |
| Expand a card | [ExpandableCard](widgets/expandablecard.md) |
| Count down from a duration | [Countdown](widgets/countdown.md) |
| Complete onboarding steps | [Checklist](widgets/checklist.md) |
| Reveal covered content | [Veil](widgets/veil.md) |
| Display raw RGBA pixels or an encoded image | [Image](widgets/image.md) |
| Accept files | [Dropzone](widgets/dropzone.md) |
| Replace a profile photo | [AvatarUpload](widgets/avatarupload.md) |
| Draw freehand strokes | [SignaturePad](widgets/signaturepad.md) |
| Choose several items with chips and checkboxes | [MultiSelect](widgets/multiselect.md) |
| Choose an inclusive date range in a popup | [DateRangePicker](widgets/daterangepicker.md) |
| Select dates in an inline calendar | [RangeCalendar](widgets/rangecalendar.md) |
| Choose hours and minutes in a popup | [TimePicker](widgets/timepicker.md) |
| Select an item on a wheel | [WheelPicker](widgets/wheelpicker.md) |
| Set hours and minutes on a clock face | [TimeDial](widgets/timedial.md) |
| Measure a value on a graduated scale | [RulerSlider](widgets/rulerslider.md) |
| Filter a distribution with two handles | [HistogramSlider](widgets/histogramslider.md) |
| Pick a value | [Select](widgets/select.md) · [DatePicker](widgets/datepicker.md) · [NumberInput](widgets/numberinput.md) · [ColorPicker](widgets/colorpicker.md) |
| Choose values | [Checkbox](widgets/checkbox.md) · [Switch](widgets/switch.md) · [Slider](widgets/slider.md) · [Segmented](widgets/segmented.md) |
| Switch tabs with icons | [PillTabs](widgets/pilltabs.md) |
| Follow a path or change page | [Breadcrumb](widgets/breadcrumb.md) · [Pagination](widgets/pagination.md) |
| Display a notice with an optional dismiss button | [Alert](widgets/alert.md) |
| Show how much work is complete | [Progress](widgets/progress.md) |
| Compare usage with a limit | [Meter](widgets/meter.md) |
| Indicate work in progress | [Spinner](widgets/spinner.md) |
| Reserve space while content loads | [Skeleton](widgets/skeleton.md) |
| Synchronize loading placeholders | [SkeletonGroup](widgets/skeletongroup.md) |
| Show the state of a job | [StatusSpinner](widgets/statusspinner.md) |
| Show an event in an activity list | [TimelineItem](widgets/timelineitem.md) |
| Display a goal as a circular percentage | [ProgressRing](widgets/progressring.md) |
| Label a state with a semantic color | [StyledBadge](widgets/styledbadge.md) |
| Display initials and presence | [Avatar](widgets/avatar.md) |
| Show a team in a row of avatars | [AvatarGroup](widgets/avatargroup.md) |
| Offer an action when a collection is empty | [EmptyState](widgets/emptystate.md) |
| Edit text in place | [InlineEdit](widgets/inlineedit.md) |
| Adjust a number by dragging | [Scrub](widgets/scrub.md) |
| Edit a currency amount | [MoneyInput](widgets/moneyinput.md) |
| Record a keyboard shortcut | [ShortcutRecorder](widgets/shortcutrecorder.md) |
| Search and select an emoji | [EmojiPicker](widgets/emojipicker.md) |
| Choose a primary or related command | [SplitButton](widgets/splitbutton.md) |
| Toggle text styles or select alignment | [ToggleGroup](widgets/togglegroup.md) |
| Confirm a destructive action | [ConfirmButton](widgets/confirmbutton.md) |
| Show the result of a command | [StatusButton](widgets/statusbutton.md) |
| Toggle reactions and counts | [Reactions](widgets/reactions.md) |
| Select light, dark or system mode | [ThemeSwitcher](widgets/themeswitcher.md) |
| Switch between light and dark | [ThemeToggle](widgets/themetoggle.md) |
| Open an account menu | [UserMenu](widgets/usermenu.md) |
| Reveal row commands with a drag | [SwipeItem](widgets/swipeitem.md) |
| Expand a group of creation commands | [SpeedDial](widgets/speeddial.md) |
| Inspect a line or filled area | [LineChart](widgets/linechart.md) |
| Compare grouped or stacked bars | [BarChart](widgets/barchart.md) |
| Read the shares of a total | [DonutChart](widgets/donutchart.md) |
| Inspect used and free space | [PatternMeter](widgets/patternmeter.md) |
| Read a fraction as a percentage | [Gauge](widgets/gauge.md) |
| Sort columns and select a row | [Table](widgets/table.md) |
| Expand a tree branch | [TreeNode](widgets/treenode.md) |
| Choose a file in a tree | [TreeLeaf](widgets/treeleaf.md) |
| Show a list row with a time and selection | [StyledListItem](widgets/styledlistitem.md) |
| Reorder items by dragging | [ReorderList](widgets/reorderlist.md) |
| Expand an answer | [Accordion](widgets/accordion.md) |
| Build only the rows near the viewport | [VirtualList](widgets/virtuallist.md) |
| Show progress through steps | [Stepper](widgets/stepper.md) |
| Navigate | [NavSection](widgets/navsection.md) · [NavItem](widgets/navitem.md) · [Tabs](widgets/tabs.md) |
| Open an overlay | [Dialog](widgets/dialog.md) · [Sheet](widgets/sheet.md) · [CommandPalette](widgets/commandpalette.md) |
| Display text | [Text](widgets/text.md) · [StyledText](widgets/styledtext.md) · [Heading](widgets/heading.md) · [Badge](widgets/badge.md) |
| Choose colors | [Appearance](widgets/appearance.md) · [AccentSwatch](widgets/accentswatch.md) |
| Arrange children | [Row](widgets/row.md) · [Column](widgets/column.md) · [Box](widgets/box.md) · [Container](widgets/container.md) |
| Divide space | [Spacer](widgets/spacer.md) · [Gap](widgets/gap.md) · [Separator](widgets/separator.md) · [Split](widgets/split.md) |
| Keep content reachable | [Scroll](widgets/scroll.md) · [ScrollArea](widgets/scrollarea.md) · [Responsive](widgets/responsive.md) |
| Group content | [Card](widgets/card.md) · [CardSurface](widgets/cardsurface.md) · [Group](widgets/group.md) · [Empty](widgets/empty.md) |

## Connect the application

- [Host](host.md) covers startup, shutdown and deferred work.
- [Views](views.md) describes payloads and message translation.
- [Layout](layout.md) explains dimensions, wrapping and scroll requests.
- [Navigation](navigation.md) connects a sidebar, a drawer and commands.
- [Window events](subscriptions.md) covers timers, file drops and closing.

[UI handbook](../README.md) · [Compare hosts](../inventory.md) · [Terminal handbook](../tui/README.md)
