# `Std.Process.CommandLine`

Parse command-line arguments and generate help from the same declarations.
`Parse(App, Words)` takes an `Application` and an `array of string`, so callers can
pass `Std.Process.Arguments()` or supply their own argument list. It performs no I/O.
The current process supplies that list through [`Std.Process`](../process.md).

```pascal
program Greet;

uses Std.Console as Console;
uses Std.Process as Process;
uses Std.Process.CommandLine as Cli;

begin
  const App: Cli.Application := Cli.Application(
    Root := Cli.Command(
      Name := 'greet',
      Arguments := [Cli.ArgumentSpec(Name := 'NAME')],
      Examples := ['greet Ada']
    )
  );

  case Cli.Parse(App, Process.Arguments()) of
    when Ok(Cli.Outcome.Parsed(const Call: Cli.Invocation)):
      Console.WriteLn('Hello, ' + Call.Arguments[0]);
    when Ok(Cli.Outcome.Help(const Help: string)):
      Console.Write(Help);
    when Ok(Cli.Outcome.Version(const Version: string)):
      Console.WriteLn(Version);
    when Error(Cli.ParseError.Invalid(const Path: string, const Message: string)):
      Console.WriteErrorLn(Message + '. See ' + Path + ' --help.');
      Process.SetExitCode(2);
  end case;
end;

end program;

```

## Command declarations

- Set `Application.Root` to the default command and list subcommands in
  `Application.Subcommands`. A top-level subcommand has an empty `Parent`.
  For `app build run`, declare `run` with `Parent := ['build']`.
  Subcommands precede the selected command's options and positional arguments.
- Declare shared options in `Application.GlobalOptions`. They are available before
  or after a subcommand. `--` ends option parsing.
- Global options appear in root help and, by default, in subcommand help.
  Set `Application.ShowGlobalOptionsInSubcommandHelp` to `false` to replace
  their listings in subcommand help with a reference to root help.
- A command declares positional arguments in order with `ArgumentSpec`.
  They are required by default. Mark the final one `Repeatable` to accept
  additional values.
- `OptionSpec` declares a canonical name, optional aliases, and a kind
  (`Flag`, `Text`, or `Integer`). Set `Required` for an explicit value or
  `DefaultValue` for an optional fallback. `Choices` restricts accepted spellings.
  `Repeatable` permits the option to occur several times.
- Within each command, option names and aliases must be unique. The parser
  reserves `--`, `--help` and `-h`, plus `--version` when the application
  provides a version.
- `--help` and `-h` show help for the selected command. A nonempty
  `Application.Version` enables `--version`. These switches bypass argument
  and option requirements. Help aligns names and descriptions in columns and
  indents continuation lines under the description.

## Parsing and results

Names and values are case-sensitive. Value options accept `--name VALUE` and
`--name=VALUE`. A bare flag is true and `--flag=false` sets it to false.
Integer options accept signed decimal `int64` values. Use `=` for a text option
whose value begins with a hyphen. A lone `-` is a value. After `--`, every
remaining token is positional, including empty strings.

`Outcome.Parsed` contains an `Invocation` with the selected `CommandName`,
full `CommandPath`, and positional `Arguments`. Use `GetValues(CanonicalName)` to
get typed `Value.Flag`, `Value.Text`, or `Value.Integer` entries in input order.
An absent option without a default has an empty array. Use `IsSupplied`
to distinguish explicit values from defaults. Help and version requests return
text in `Outcome.Help` or `Outcome.Version`. Parse failures return
`ParseError.Invalid` with the command path and diagnostic message.

Source files: [Std.Process.CommandLine](../../../../src/fpas/std/process/commandline.fpas) and internal helpers [Std.Process.CommandLine.Model](../../../../src/fpas/std/process/commandline/model.fpas), [Std.Process.CommandLine.Help](../../../../src/fpas/std/process/commandline/help.fpas).

The [command-line tests](../../../../tests/fpas/std/process/commandline.fpas) cover parsing, help, and error messages.
