# Application patterns

Choose one example. Save its Pascal block as `main.fpas` in an empty directory.
Run `fpas run main.fpas`. The examples below need only the installed SDK.
Use `fpas doc patterns --section "Validation and updates"` to read a single example.

## Validation and updates

Pass the current record to a function. Return an error for invalid input.
Keep the original record until the update succeeds. Use the same rule for a form, a CLI option, or an import.

```pascal run
program Preferences;

uses Std.Console as Console;
uses Std.Test.Assert as Assert;
uses Std.Text.Strings as Strings;

type Settings = record
  public LabelText: string;
  public Enabled: boolean := true;
end record;

type Problem = error
  EmptyLabel;
end error;

function Rename(Current: Settings; Input: string): result of (Settings, Problem);
begin
  const Value: string := Strings.Trim(Input);
  if Value = '' then
    return Error(Problem.EmptyLabel);
  end if;

  return Ok(
    Current with
      LabelText := Value;
    end with
  );
end function;

begin
  const Initial: Settings := Settings(LabelText := 'Inbox');
  Assert.IsTrue(Rename(Initial, '  ') is Error(Problem.EmptyLabel));
  const Saved: Settings := Rename(Initial, '  Work  ').Unwrap();

  Assert.Equal('Inbox', Initial.LabelText);
  Assert.IsTrue(Saved.Enabled);
  Console.WriteLn(Saved.LabelText);
end;

end program;

```

```text stdout
Work
```

Use `option` for a missing value when there is no failure to explain.
Use `result` when the caller must distinguish error cases. Use `try` to propagate a compatible error.

## Filter, group, and sort

Keep the data in typed arrays. Count each nonempty label in a dictionary.
Sort the labels before you present the report.

```pascal run
program Report;

uses Std.Collections.Arrays as Arrays;
uses Std.Console as Console;
uses Std.Text.Format as Format;

function HasText(Value: string): boolean;
begin
  return Value <> '';
end function;

begin
  const Labels: array of string := ['work', '', 'home', 'work'];
  var Counts: dict of string to int64 := [:];
  var Names: array of string := [];
  for LabelText: string in Arrays.Filter(Labels, HasText) do
    if not (LabelText in Counts) then
      Names := Names + [LabelText];
      Counts[LabelText] := 0;
    end if;

    Counts[LabelText] := Counts[LabelText] + 1;
  end for;

  for Key: string in Arrays.Sort(Names) do
    Console.WriteLn(Key + ' ' + Format.Int64(Counts[Key], Format.Radix.Decimal));
  end for;
end;

end program;

```

```text stdout
home 1
work 2
```

For large reports, append keys with `Std.Collections.ArrayList`. For a transformation, see `fpas doc Std.Collections.Arrays.Map`.

## Save and load JSON

Write a preference to a temporary file. The scoped owner removes the file at block exit.
The example writes its own input, so it treats an I/O failure as a failed check.
For user input, handle both I/O and parse errors before using the document.

```pascal run
program PreferenceFile;

uses Std.Console as Console;
uses Std.Io.Fs.File as File;
uses Std.Io.Fs.Temp as Temp;
uses Std.Test.Assert as Assert;
uses Std.Text.Json as Json;

begin
  using const Scratch: Temp.Entry := Temp.CreateFile('.', 'settings-').Unwrap();
  const Path: string := Temp.Path(Scratch).Unwrap();
  discard File.WriteText(Path, Json.Quote('Inbox')).Unwrap();

  const Bytes: array of uint8 := File.ReadBytes(Path).Unwrap();
  const Document: Json.JsonDocument := Json.Parse(Bytes).Unwrap();
  Assert.Equal(Json.JsonValue.StringValue('Inbox'), Document.GetNode(Document.Root).Value);
  Console.WriteLn('loaded');
end;

end program;

```

```text stdout
loaded
```

To keep a completed file, use `fpas doc Std.Io.Fs.Temp.Publish`.
To replace an existing file, check `fpas doc Std.Io.Fs.Temp.PublishReplacingDurable`.

## Bounded background tasks

Use `Tasks.MapBounded` to limit independent operations. Return a result from each operation.
Collect the results in input order. Write the report from one owner.

```pascal run
program Batch;

uses Std.Console as Console;
uses Std.Execution.Tasks as Tasks;
uses Std.Test.Assert as Assert;
uses Std.Text.Strings as Strings;

type Problem = error
  Blank;
end error;

function Clean(Input: string): result of (string, Problem);
begin
  const Value: string := Strings.Trim(Input);
  if Value = '' then
    return Error(Problem.Blank);
  end if;

  return Ok(Value);
end function;

begin
  const Inputs: array of string := [' draft ', 'ready '];
  const Values: array of string := Tasks.MapBounded(Inputs, 2, Clean).Unwrap();

  Assert.Equal(2, Values.Length());
  Console.WriteLn(Strings.Join(Values, ', '));
end;

end program;

```

```text stdout
draft, ready
```

An expected error stops admission and requests cancellation of active siblings. Completed writes stay visible.
For explicit lifetime control, use `fpas doc Std.Execution.Tasks.Run`, `Start`, `Cancel`, and `Join`.
For an interactive application, start a job from an update and deliver the reply as a message.

## Separate logic from input and output

| Decision | Example to read |
| --- | --- |
| Share rules between a program and tests | `fpas doc projects --section Examples` |
| Test a deadline, then wait for the next event | `fpas doc language --section "Share application logic with tests"` |
| Choose an item in a desktop form | `fpas doc gui` |
| Change focus or check terminal input | `fpas doc tui` |
| Send progress, cancel work, or subscribe to events | `fpas doc mvu --section "Deferred work"` and `fpas doc mvu --section Subscriptions` |
| Check a failed assertion | `fpas doc testing --section "Diagnose a failed assertion"` |

Keep data and selection in the model. Let an input event produce a message.
Apply a pure update before the host draws the next view. Pass the current time into rules that depend on a clock.
