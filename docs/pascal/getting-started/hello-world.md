# Hello world

Put the directory that contains `fpas` on your `PATH`.
If you [built the SDK from source](../program-structure/build/bootstrap.md), use the repository's `bin/` directory.
In an empty directory, save this program as `hello.fpas`.

```pascal run
program Hello;

uses Std.Console as Console;

begin
  Console.WriteLn('Hello, world!');
end;

end program;

```

## Compile and run

On x86-64 Linux or WSL, run these commands from the directory that contains `hello.fpas`.

```sh
fpas build hello.fpas ./hello
./hello
```

In Windows PowerShell, run these commands.

```powershell
fpas build hello.fpas .\hello.exe
.\hello.exe
```

The program writes this line.

```text stdout
Hello, world!
```

Next, [calculate a receipt](first-program.md) with a typed function.

## Program layout

- `program Hello;` declares the program name. You can also use a dotted name
  such as `program App.Main;`. Each part must be a valid identifier.
- `uses Std.Console as Console;` imports the console unit with the local alias
  `Console`.
- `begin ... end;` is the main statement block.
- `end program;` closes the program file. Every statement and top-level
  declaration ends with `;`.

The [compiler test program](../../../tests/fpas/compiler/hello.fpas) shows another console call. See [getting started](README.md) for the language overview.
