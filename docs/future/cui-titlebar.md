# Title bar gaps

FPAS exposes CUI's app-drawn [title bar](../ui/gui/app-chrome/title-bar.md)
with `Desktop.Options.CustomTitleBar`. CUI removes the system caption only on
Windows; elsewhere the bar draws without window buttons. See the
[desktop GUI application gaps](gui-app-gaps.md) for priorities.

- [ ] Accept the title bar in the gallery with captures and native Windows frame
  checks: resize edges, the shadow, dragging, double-click to maximize and Snap
  layouts on the maximize button (`HTMAXBUTTON`). CI compilation and WASM
  screenshots do not cover native window decorations.
- [ ] Track an upstream X11 frame. The fork branch `codex/cui-titlebar-testing`
  keeps a prototype for it, for the runtime toggle `cui_app_set_custom_title_bar`
  and for `cui_split`'s `.fixed_first`.
- [ ] Keep macOS on the system frame until it can be implemented and validated
  on macOS.

## References

- [Windows title-bar customization](https://learn.microsoft.com/en-us/windows/apps/develop/title-bar)
- [Win32 custom window frames](https://learn.microsoft.com/en-us/windows/win32/dwm/customframe)
- [CUI title bar component](https://github.com/yappologistic/CUI/blob/master/docs/components-more.md#title-bar)
