# Runtime gaps

## Targets

- Add [ARM64 Linux and Windows](../pascal/program-structure/projects/native-targets.md#arm64).
- Add [FreeBSD on x86-64](../pascal/program-structure/projects/native-targets.md#freebsd-on-x86-64).
- Add macOS with Mach-O output and Darwin runtime bindings.
- Add static ELF linking with a compatible C runtime, such as musl.

## Deferred execution features

- Add explicit worker pools (`Std.Execution.Threads.Pools`) only if measurements show a bottleneck in shared workers.
  Use a bounded queue and a configurable worker count.
- Allow process-owned actors or threads to outlive their creating scope only if an application cannot use a top-level scope.
