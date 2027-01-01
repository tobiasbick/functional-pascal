# Target directives

Use `#if`, `#elsif`, `#else`, and `#endif` to select FPAS source for the build
target. The compiler selects the first true branch and checks only the selected
FPAS code. If no condition is true, it selects the `#else` branch when present.

```pascal run
program PlatformProcessId;

uses Std.Console as Console;

#if target.os = 'windows' and target.arch = 'x86_64'
library Host
  windows 'kernel32.dll';
end library;

function NativeProcessId(): uint32 external Host name 'GetCurrentProcessId';
#elsif target.os = 'linux' and target.arch = 'x86_64'
library Host
  linux 'libc.so.6';
end library;

function NativeProcessId(): int32 external Host name 'getpid';
#elsif target.os = 'freebsd' and target.arch = 'x86_64'
library Host
  freebsd 'libc.so.7';
end library;

function NativeProcessId(): int32 external Host name 'getpid';
#else
#error 'Unsupported target for ProcessId'
#endif
function ProcessId(): int64;
begin
  return cast NativeProcessId() as int64;
end function;

begin
  if ProcessId() <= 0 then
    panic('Invalid process ID');
  end if;

  Console.WriteLn('process found');
end;

end program;

```

```text stdout
process found
```

## Conditions

| Property | Native host | [WebAssembly checks](../../program-structure/cli/cli.md#webassembly-checks) |
| --- | --- | --- |
| `target.os` | `'windows'`, `'linux'`, or `'freebsd'`. WSL uses `'linux'`. | `'freestanding'`, `'wasi'` or `'web'` |
| `target.arch` | `'x86_64'` | `'wasm32'` |

Compare either property with a single-quoted string using `=` or `<>`. Combine
comparisons with `not`, `and`, and `or`, in that order of precedence. Use
parentheses to group conditions. Write directive names, properties, and operators
in lowercase. For example, write `#if target.os = 'linux'`.
String comparisons are case-sensitive. The value `'Linux'` differs from `'linux'`.

These properties describe the build target. Use `fpas env` to see the target
of the installed compiler. Use [`Std.Process.Platform()`](../../std/process.md)
when a running program needs the operating system at run time.

## Source selection

- Start each directive on its own line. Spaces and tabs may precede `#`.
  A `//` comment may follow the directive. Directive strings end on the same line.
- Nest conditional groups as needed. Each `#if` ends with `#endif` and can have
  zero or more `#elsif` branches followed by at most one `#else`.
- The compiler validates directive syntax in all branches. It reports `FP1110`
  for invalid directives and preserves original source locations.
- An active `#error 'message'` stops compilation with `FP1111`. The compiler
  ignores its message in an inactive branch. Double an apostrophe to include
  it in the message.
- A directive in a comment or an active multiline string is literal text.
  `#10` and other [character codes](comments.md#string-literals-and-character-codes)
  keep their meaning, including at the start of a line.

See [C imports](../functions/c-imports.md) for library names, signatures, and
loading rules.

The [directive tests](../../../../tests/fpas/compiler/conformance/analysis/targetdirectives.fpas) exercise branch selection and diagnostics. See [basics](README.md) for source encoding.
