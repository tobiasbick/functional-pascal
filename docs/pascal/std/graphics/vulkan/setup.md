# Vulkan setup

[`WithPresentation`](../vulkan.md) and [`WithRenderer`](../../graphics.md) open the installed Vulkan loader for the duration of a call.
Windows uses `vulkan-1.dll`. Linux uses `libvulkan.so.1`.
A [window-only program](../../ui/window.md) does not load Vulkan.

## Select the surface

Resolve `vkGetInstanceProcAddr` in the loader.
Use it for global and instance commands. Resolve device commands through `vkGetDeviceProcAddr`.
The instance requests Vulkan 1.1 when available. It can use the 1.0 path without the version query.
The instance needs `VK_KHR_surface` and an extension for the actual window protocol.

| Protocol | Extension | Borrowed state |
| --- | --- | --- |
| Win32 | `VK_KHR_win32_surface` | Module and window handle |
| X11 | `VK_KHR_xcb_surface` | XCB connection and window ID |
| Wayland | `VK_KHR_wayland_surface` | Display and configured surface |

The presenter creates the surface before selecting a physical device.
The FPAS bindings use the native 64-bit ABI and keep native handles private.

## Select the device

Check `VK_KHR_swapchain`, graphics support and presentation support for this surface.
Check the [surface capabilities](swapchain.md), including the requested presentation mode.
Prefer a device with a nonempty family that supports both operations.
If necessary, use separate graphics and presentation families. Request one queue per selected family.
A CPU device is a valid choice. `Info.DeviceType` reports 4 for a CPU.

Enable [presentation fences](submission.md) only after checking matching instance and device extensions and the device feature.
`Info.PresentFences` reports the result.

## Diagnose failure

| `VulkanError` | Check |
| --- | --- |
| `WindowFailed` | Read the nested window error. Use a live window on its owner thread. |
| `MissingLoader` or `MissingCommand` | Check the system Vulkan installation and the entry point. |
| `MissingExtension` | Check the named instance or surface extension on the selected desktop. |
| `NoDevice` | Read the device selection reason. A graphics queue alone cannot present. |
| `Unsupported` | Check the format, image usage and requested presentation mode. |
| `InvalidReply` | Inspect the failing operation and the returned count or index. |
| `Native` | Keep both the operation name and the signed Vulkan result. |

A setup failure releases the objects already created. The window remains with the caller.
The [2D renderer](textures.md) creates its own device resources within this same scope.
Each new scope has a separate presentation number on the owning window.

## Source

- [Shared loader and presentation scope](../../../../../src/fpas/std/graphics/vulkan/scope.fpas)
- [Dispatch and session state](../../../../../src/fpas/std/graphics/vulkan/driver.fpas)
- [Extension enumeration and feature requirements](../../../../../src/fpas/std/graphics/vulkan/extensions.fpas)
- [Loader version, instance and native surfaces](../../../../../src/fpas/std/graphics/vulkan/instance.fpas)
- [Physical device and queue selection](../../../../../src/fpas/std/graphics/vulkan/adapters.fpas)
- [Logical device, enabled features and queues](../../../../../src/fpas/std/graphics/vulkan/device.fpas)
