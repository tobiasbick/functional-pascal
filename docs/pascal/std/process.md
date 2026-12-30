# `Std.Process`

Command-line arguments, the running process, and its exit status. Import as
`uses Std.Process as Process;`. The compiler declares this
[intrinsic unit](../../../src/fpas/compiler/compiler/source/units/builtins.fpas).

## Routines

- `function Arguments(): array of string;` — returns the command-line arguments
  after the executable name, in order. The array includes empty strings and
  values starting with `-`.
- `function Platform(): string;` — returns `'windows'` or `'linux'` for the
  operating system of the executable. Use this value to select OS-specific behavior.
- `function ExecutablePath(): string;` — returns the path of the running
  executable, or an empty string if the host has no UTF-8 path.
- `function Environment(Name: string): result of (string, Std.Io.Fs.IoError);` —
  returns the UTF-8 value of environment variable `Name`, `NotFound` when unset,
  or `InvalidText` when `Name` or its value is invalid.
- `procedure SetExitCode(Code: uint8);` — sets the process exit status on normal
  completion. Execution continues and scoped resources are released as usual.
  The last call wins. The default is zero, and a runtime failure takes precedence.
  This procedure is forbidden in `parallel` blocks.

Use process operations outside [contracts](../language/functions/contracts.md).

Ctrl+C, `SIGTERM`, and a closed console cancel the program at its next host
call or task poll. Scoped resources are released before the process exits
with the termination status. A second request exits at once. See
[termination requests](../program-structure/runtime/native-process.md#termination-requests).

Use [Std.Process.CommandLine](process/commandline.md) to parse the argument list and
generate command help.
Use [Std.Process.Child](process/child.md) to start and observe other processes.
Use [Std.Process.Signals](process/signals.md) to handle the current process's termination requests.
Use [Std.Process.Directories](process/directories.md) to resolve standard user and temporary directory paths.
Use [Std.Process.EnvironmentVariables](process/environmentvariables.md) to capture a read-only snapshot of the process environment.

## Example

```pascal
program ArgsDemo;

uses Std.Console as Console;
uses Std.Process as Process;

begin
  for Arg: string in Process.Arguments() do
    Console.WriteLn(Arg);
  end for;
end;

end program;

```

The [native process tests](../../../tests/native/process/streams.fpas) exercise
arguments, environment variables, and exit status.
