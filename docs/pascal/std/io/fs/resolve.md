# `Std.Io.Fs.Resolve`

Import with `uses Std.Io.Fs.Resolve as Resolve;`.

`Planned(Raw)` returns the absolute path of an existing or planned entry.
It normalizes the path, resolves the longest existing ancestor through the
filesystem, then adds the missing components. A dangling symbolic link
returns an error. A regular file cannot serve as an ancestor. Use this
function to display or prepare a destination. The filesystem can change
between path resolution and a later open.

For paths that already exist, use [`Path.Canonical`](path.md#resolve-native-paths).
To open a file from a directory handle, use [`File.OpenRoot`](file.md#open-relative-to-a-directory).

[Source](../../../../../src/fpas/std/io/fs/resolve.fpas) ·
[SDK test](../../../../../tests/fpas/std/io/fs/complete.fpas)
