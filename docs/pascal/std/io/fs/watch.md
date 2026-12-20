# `Std.Io.Fs.Watch`

Import with `uses Std.Io.Fs.Watch as Watch;`. A watch reports when to scan a
directory again. Open the watch before the first scan so it can observe changes
during that scan.

| Function | Result |
| --- | --- |
| `Watch.Open(Path)` | `result of (Handle, Fs.IoError)` |
| `Watch.Wait(Handle, TimeoutMs)` | `Ok(true)` for a change, `Ok(false)` for timeout, or `Error(IoError)` |

Bind the handle with `using const`. The runtime stops the watch at scope exit.
`TimeoutMs` is `uint64` in milliseconds. Zero checks for pending notifications.

A change means that the view of the watched directory may be stale.
Scan the directory again after `Ok(true)`. The operating system can combine
multiple changes into one notification. An overflow also requests a fresh scan.
The watch covers the directory and its immediate entries on Windows and Linux.

If the watched directory disappears or stops supporting notifications, reopen
the watch after the path becomes available. A symbolic link in the final path
segment is rejected.

```pascal fragment=declarations
uses Std.Io.Fs.Directory as Dir;
uses Std.Io.Fs.Watch as Watch;

procedure CheckForChanges(Path: string);
begin
  using const Changes: Watch.Handle := Watch.Open(Path).Unwrap();
  const Initial: array of string := Dir.List(Path).Unwrap();
  if Watch.Wait(Changes, 1000).Unwrap() then
    const Current: array of string := Dir.List(Path).Unwrap();
  end if;
end procedure;
```

## Read native events

`OpenEvents(Path, Recursive)` opens a scoped event source.
`NextEvents(Handle, TimeoutMs)` returns a batch of `Change` records or an empty
array on timeout. Windows and Linux report relative paths for additions,
removals, modifications and rename sides. A `Rescan` event has path `.`.
Rebuild the caller's view of the watched root when this event arrives.

The host can combine events and reports `Rescan` after queue overflow.
Linux also requests a rescan when a recursive directory change requires a
new set of watches. Linux supports up to 4096 watched directories per handle.

## Report changed paths

Open a watch on the root, then call `Snapshot(Path, Recursive, MaxEntries)` on
the same root to record the initial tree. Pass the watch and state to
`WaitChanges(Handle, var State, TimeoutMs)`. It returns an
array of `Change` records with `RelativePath` and `Kind: ChangeKind` (`Added`, `Removed` or
`Modified`). An empty result means that the deadline elapsed without a detected
change. It updates the baseline after each successful scan. Exceeding `MaxEntries`
returns `Limit`. Symlinks are recorded without following their targets.

`WaitChanges` scans immediately, then scans again after a notification or a
wait of up to 100 ms. A recursive snapshot includes descendants. Each scan
compares entry identity and metadata. A rename can report a removal and an
addition. Changes between snapshots can be combined or missed, including a
file created and removed between scans.

See [Directory](directory.md) to scan entries and [IoError](../fs.md#errors-and-effects)
for error tags.

[Source](../../../../../src/fpas/std/io/fs/watch.fpas) ·
[SDK test](../../../../../tests/fpas/std/io/fs/watch.fpas) ·
[Concurrent watch test](../../../../../tests/fpas/std/io/fs/watch_pool.fpas)
