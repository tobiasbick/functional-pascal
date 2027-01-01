# Desktop handbook

[Build a first window](first-app.md) with `Std.Ui.Gui`. The app supplies a model, an update and a view.
Use [desktop tests](testing.md) to check a control without opening a window.
The host draws the view with CUI. It dispatches widget messages after drawing the frame.
Choose a [window renderer](renderers.md) for hardware Vulkan or CUI software drawing.

![Workspace with input fields, a split divider and preferences](images/controls.png)

## Example context

The widget pages use [checked body fragments](../../../program-structure/build/documentation-examples.md).
All units below use the `Std.Ui.Gui` prefix.
Import `Views`, `Layout`, `Inputs` and `Icons` under their short names. Import `Navigation` as `Nav`.

| Unit | Alias | Examples |
| --- | --- | --- |
| `Capture` | `Cap` | [file drops and signatures](capture.md) |
| `Pickers` | `P` | [pickers](pickers.md) |
| `Actions` | `A` | [actions](actions.md) |
| `Charts` | `Charts` | [charts](charts.md) and [more charts](visualization.md) |
| `Data` | `D` | [data display](data.md) |
| `Ai` | `AI` | [conversation controls](ai.md) |
| `Canvas` | `Board` | [canvas editors and bars](canvas.md) |
| `Creative` | `Art` | [creative controls](widgets/creative.md) |
| `Instruments` | `Ins` | [instruments](widgets/instrument.md) |
| `Developer` | `Dev` | [developer tools](developer.md) |
| `Files` | `Files` | [file controls](files.md) |
| `Files.Web` | `Web` | [read and save browser files](browser-files.md) |
| `Audio` | `Au` | [mixer controls](audio.md) and [voice](voice.md) |
| `Motion` | `Mo` | [effects and media controls](motion.md) |
| `Planning` | `Plan` | [boards and calendars](planning.md) |
| `Social` | `Social` | [conversation and media](social.md) |
| `Code` | `Code` | [code and JSON](code.md) |
| `Grid` | `G` | [data grids](grid.md) |
| `Disclosure` | `X` | [disclosure controls](disclosure.md) |
| `Feedback` | `F` | [feedback controls](feedback.md) |
| `Selection` | `Selection` | [selection controls](selection.md) |

The test declares `type View = Views.View of [string];`. Return `Sample` from a view function that sends string messages.
For an application with a message enum, translate each action or proposed value into the corresponding case.

Use stable, nonempty IDs without slashes. Separate repeated IDs with [Scope](widgets/scope.md).
Keep values in the model. The host can redraw during live resize without dispatching messages.

## Find a view

| Task | View constructors |
| --- | --- |
| Arrange children | [Row](widgets/row.md) · [Column](widgets/column.md) · [Box](widgets/box.md) · [Container](widgets/container.md) |
| Divide space | [Spacer](widgets/spacer.md) · [Gap](widgets/gap.md) · [Separator](widgets/separator.md) · [Split](widgets/split.md) |
| Adapt to the viewport | [Scroll](widgets/scroll.md) · [ScrollArea](widgets/scrollarea.md) · [Responsive](widgets/responsive.md) |
| Group content | [Card](widgets/card.md) · [CardSurface](widgets/cardsurface.md) · [Group](widgets/group.md) · [Empty](widgets/empty.md) |
| Navigate pages | [NavSection](widgets/navsection.md) · [NavItem](widgets/navitem.md) · [Breadcrumb](widgets/breadcrumb.md) · [Pagination](widgets/pagination.md) |
| Switch tabs or show steps | [Tabs](widgets/tabs.md) · [PillTabs](widgets/pilltabs.md) · [Stepper](widgets/stepper.md) |
| Build a desktop window | [TitleBar](widgets/titlebar.md) · [Desktop](widgets/desktop.md) |
| Open a modal or sheet | [Dialog](widgets/dialog.md) · [StyledDialog](widgets/styleddialog.md) · [DialogFooter](widgets/dialogfooter.md) · [Sheet](widgets/sheet.md) |
| Present commands | [Menu](widgets/menu.md) · [ContextMenu](widgets/contextmenu.md) · [CommandPalette](widgets/commandpalette.md) · [Popover](widgets/popover.md) |
| Trigger an action | [Button](widgets/button.md) · [IconButton](widgets/iconbutton.md) · [StyledButton](widgets/styledbutton.md) · [ButtonGroup](widgets/buttongroup.md) |
| Copy or confirm | [CopyButton](widgets/copybutton.md) · [HoldButton](widgets/holdbutton.md) · [ConfirmButton](widgets/confirmbutton.md) · [ConfirmPopover](widgets/confirmpopover.md) |
| Offer related actions | [SplitButton](widgets/splitbutton.md) · [StatusButton](widgets/statusbutton.md) · [ToggleGroup](widgets/togglegroup.md) · [SpeedDial](widgets/speeddial.md) |
| Access account or row actions | [UserMenu](widgets/usermenu.md) · [SwipeItem](widgets/swipeitem.md) · [Reactions](widgets/reactions.md) |
| Toggle values | [Checkbox](widgets/checkbox.md) · [Switch](widgets/switch.md) · [CheckRow](widgets/checkrow.md) · [Chip](widgets/chip.md) |
| Choose one option | [Radio](widgets/radio.md) · [RadioCards](widgets/radiocards.md) · [Segmented](widgets/segmented.md) · [Select](widgets/select.md) |
| Choose several values or a score | [MultiSelect](widgets/multiselect.md) · [Rating](widgets/rating.md) |
| Set a value or range | [Slider](widgets/slider.md) · [ValueSlider](widgets/valueslider.md) · [RangeSlider](widgets/rangeslider.md) |
| Adjust a scale or distribution | [RulerSlider](widgets/rulerslider.md) · [HistogramSlider](widgets/histogramslider.md) · [Scrub](widgets/scrub.md) |
| Edit text | [TextInput](widgets/textinput.md) · [SearchInput](widgets/searchinput.md) · [TextArea](widgets/textarea.md) · [InlineEdit](widgets/inlineedit.md) |
| Label or validate an editor | [Field](widgets/field.md) · [TagInput](widgets/taginput.md) · [CodeInput](widgets/codeinput.md) · [PasswordStrength](widgets/passwordstrength.md) |
| Enter amounts or choose colors | [NumberInput](widgets/numberinput.md) · [MoneyInput](widgets/moneyinput.md) · [ColorPicker](widgets/colorpicker.md) |
| Select a date or period | [DatePicker](widgets/datepicker.md) · [DateRangePicker](widgets/daterangepicker.md) · [RangeCalendar](widgets/rangecalendar.md) |
| Choose a time or wheel item | [TimePicker](widgets/timepicker.md) · [TimeDial](widgets/timedial.md) · [WheelPicker](widgets/wheelpicker.md) |
| Capture shortcuts and emoji | [ShortcutRecorder](widgets/shortcutrecorder.md) · [EmojiPicker](widgets/emojipicker.md) |
| Import files or draw | [Dropzone](widgets/dropzone.md) · [AvatarUpload](widgets/avatarupload.md) · [Image](widgets/image.md) · [SignaturePad](widgets/signaturepad.md) |
| Display text | [Text](widgets/text.md) · [StyledText](widgets/styledtext.md) · [Heading](widgets/heading.md) · [Icon](widgets/icon.md) |
| Label a state | [Badge](widgets/badge.md) · [StyledBadge](widgets/styledbadge.md) · [Banner](widgets/banner.md) · [Alert](widgets/alert.md) |
| Navigate a document | [Link](widgets/link.md) · [Toc](widgets/toc.md) · [TocAnchor](widgets/tocanchor.md) |
| Show or hide details | [HoverCard](widgets/hovercard.md) · [ExpandableText](widgets/expandabletext.md) · [ExpandableCard](widgets/expandablecard.md) · [Veil](widgets/veil.md) |
| Indicate progress or capacity | [Progress](widgets/progress.md) · [ProgressRing](widgets/progressring.md) · [Meter](widgets/meter.md) · [Countdown](widgets/countdown.md) |
| Show pending work | [Spinner](widgets/spinner.md) · [StatusSpinner](widgets/statusspinner.md) · [Skeleton](widgets/skeleton.md) · [SkeletonGroup](widgets/skeletongroup.md) |
| Guide a workflow | [Checklist](widgets/checklist.md) · [EmptyState](widgets/emptystate.md) · [TimelineItem](widgets/timelineitem.md) |
| Show people | [Avatar](widgets/avatar.md) · [AvatarGroup](widgets/avatargroup.md) |
| Change the theme | [Appearance](widgets/appearance.md) · [AccentSwatch](widgets/accentswatch.md) · [ThemeSwitcher](widgets/themeswitcher.md) · [ThemeToggle](widgets/themetoggle.md) |
| Inspect rows | [FilterBar](widgets/filterbar.md) · [Table](widgets/table.md) · [DataGrid](widgets/datagrid.md) · [GridEdit](widgets/gridedit.md) |
| Browse a hierarchy | [TreeNode](widgets/treenode.md) · [TreeLeaf](widgets/treeleaf.md) · [TreeCell](widgets/treecell.md) · [Accordion](widgets/accordion.md) |
| Display lists | [ListItem](widgets/listitem.md) · [StyledListItem](widgets/styledlistitem.md) · [VirtualList](widgets/virtuallist.md) · [ReorderList](widgets/reorderlist.md) |
| Plot data | [LineChart](widgets/linechart.md) · [BarChart](widgets/barchart.md) · [DonutChart](widgets/donutchart.md) · [Visualization](widgets/visualization.md) |
| Display measurements | [PatternMeter](widgets/patternmeter.md) · [Gauge](widgets/gauge.md) · [Instrument](widgets/instrument.md) |
| Inspect code or files | [CodeBlock](widgets/codeblock.md) · [JsonView](widgets/jsonview.md) · [Developer](widgets/developer.md) · [Files](widgets/files.md) |
| Plan work and conversations | [Planning](widgets/planning.md) · [Social](widgets/social.md) · [Ai](widgets/ai.md) |
| Edit images, sound or playback | [Creative](widgets/creative.md) · [Audio](widgets/audio.md) · [Motion](widgets/motion.md) |

See also [input options](inputs.md) and [editing tools](editors.md).

## Connect the application

- [Host](host.md) covers startup, shutdown and deferred work.
- [Views](views.md) describes payloads and message translation.
- [Layout](layout.md) explains dimensions, wrapping and scroll requests.
- [Navigation](navigation.md) connects a sidebar, a drawer and commands.
- [Window events](subscriptions.md) covers timers, file drops and closing.

[UI handbook](../README.md) · [Compare hosts](../inventory.md) · [Terminal handbook](../tui/README.md)
