# Win32 adapter

Implement [window creation and input](window.md) before the [display transitions](display.md).
Use the installed Win32 functions with FPAS [C imports](../../../pascal/language/functions/c-imports.md).
Keep the window and Vulkan presentation on the main OS thread.

## Open one window

1. Define only the required wide Win32 functions and structures in private FPAS units.
   Use [C layouts](../../../pascal/std/interop-c.md#annotations) for the window class, creation parameters, message, rectangle and placement.
   Check the x64 field offsets and sizes against the Windows SDK.
2. Use pointer-sized parameters for `HWND`, `WPARAM`, `LPARAM` and `LRESULT`. Keep their signedness.
   Represent Win32 `BOOL` as `int32`. Save the native error on imports that document `GetLastError`.
3. Establish a [thread DPI context](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setthreaddpiawarenesscontext) before sizing the window.
   Restore the previous context on exit. Compute outer bounds from the requested client area at the selected scale.
4. Register a named FPAS window procedure. Keep its context, callback address and class name valid through teardown.
   Allocate the event storage before calling [CreateWindowExW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createwindowexw).
5. Pass the context through the creation parameter. Attach it during `WM_NCCREATE` in `GWLP_USERDATA`.
   Use `DefWindowProcW` for unhandled messages and early messages without a context.
   Handle the zero return ambiguity of `SetWindowLongPtrW` with the documented last-error check.
6. Read back the client area, show the window and handle its first paint.
   Test the title and client bounds on a real desktop before adding Vulkan.
7. Turn `WM_CLOSE` into a request. After presentation cleanup, call `DestroyWindow`.
   Clear the association during [WM_NCDESTROY](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-ncdestroy).
   Release context storage after native dispatch returns. Unregister only a class this owner registered.

Exercise failure before and after the association. Ensure that cleanup also works if creation dispatches destruction itself.
Use an owner with a stable address. An address of a temporary `var` argument expires at the call boundary.

## Dispatch and wait

- Follow the [Win32 message loop](https://learn.microsoft.com/en-us/windows/win32/winmsg/using-messages-and-message-queues).
  Drain the thread queue with `PeekMessageW`, translate and dispatch. Handle `WM_QUIT` outside the window procedure.
- Use [MsgWaitForMultipleObjectsEx](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-msgwaitformultipleobjectsex) for input, a wake event and an optional deadline.
  Include `MWMO_INPUTAVAILABLE` so inspected but unread input can wake the loop. Check for wait failure.
- Validate `WM_PAINT` with a balanced paint pair. Request redraw outside the callback.
  On `WM_SIZE`, query the full client rectangle. Treat minimization as suspension.
- Apply the suggested rectangle on [WM_DPICHANGED](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged) in windowed mode.
  Recheck the dimensions. Combine nested resize messages into one revision.
- Handle ordinary and system key messages. Consume Alt+Enter once. Preserve Alt+F4 and system handling of Alt+Tab.
  Convert wheel screen positions to client coordinates. Keep signed coordinates on monitors left of the primary display.
- Vulkan [window system calls](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html) can dispatch Win32 messages.
  Never hold a lock that the procedure needs during acquire, presentation or shutdown.

## Change a monitor mode

1. Map monitors to device names with monitor enumeration and monitor information.
   Use [EnumDisplaySettingsExW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enumdisplaysettingsexw) for current and selectable modes.
   Initialize the structure size on each call.
2. For borderless mode, save placement and styles, remove the frame and apply the monitor bounds with a frame change.
   Keep the desktop mode unchanged.
3. For a physical change, test the exact device and mode with `CDS_TEST`.
   Call [ChangeDisplaySettingsExW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-changedisplaysettingsexw) with `CDS_FULLSCREEN` only after a successful test.
   Check the returned display status directly. Never request a registry update.
4. Re-enumerate on `WM_DISPLAYCHANGE`. Distinguish the requested mode from an unrelated display change.
   Check actual dimensions and rate before confirmation. Apply the [restoration rules](display.md#temporary-monitor-mode).
