# Std.Io.Streams.Delimited

Import with `uses Std.Io.Streams.Delimited as Fields;`.
Use `Create(Separator, MaxBytes)` to split bytes on an exact sequence of 1 through 65,536 bytes.
Use `Lines(MaxBytes)` to split at LF or CRLF. A lone CR is data.
The budget excludes the separator. Invalid sizes return `Fs.IoError.Limit`.

Pass the same scanner and [reader](readers.md) to `Next(var State, var Reader, Input, Limit)`.
The scanner tracks a partially matched separator across blocks.
The reader retains all bytes after the match. A trailing separator produces no extra field.

| Outcome | Meaning |
| --- | --- |
| `Field(Data, true)` | The separator ended the field. Data can be empty. |
| `Field(Data, false)` | Input ended after the final bytes. A partial separator counts as data. |
| `EndOfStream` | No field remains. |
| `WouldBlock` | Keep both states. Retry when more bytes are available. |
| `TooLong` | The scanner discarded one oversized field through its terminator or end of input. The next call starts a new field. |

A [transfer error](transfer.md#handle-failures) preserves the partial field and separator match for a retry.
The scanner holds at most `MaxBytes` of field data plus delimiter state and buffer allocation overhead.

## Decode complete lines

The CR and LF fall in different blocks. Decode each line with [Utf8](../../text/utf8.md) after scanning it.

```pascal run
program SplitLines;

uses Std.Console as Console;
uses Std.Io.Fs as Fs;
uses Std.Io.Streams.Delimited as Lines;
uses Std.Io.Streams.Memory as Memory;
uses Std.Io.Streams.Readers as Readers;
uses Std.Io.Streams.Transfer as Transfer;
uses Std.Text.Utf8 as Utf8;

function NeverCancelled(): boolean;
begin
  return false;
end function;

begin
  const Data: array of uint8 := ('one' + #13 + #10 + 'two').ToUtf8Bytes();
  const Input: Memory.Source := Memory.Open(Data, 0, Data.Length()).Unwrap();
  const Limit: Transfer.Deadline := Transfer.Start(5000, NeverCancelled).Unwrap();
  var Reader: Readers.Reader of [Memory.Source, Fs.IoError] := Readers.Create(
    4, None, Memory.Pull
  ).Unwrap();
  var State: Lines.Scanner := Lines.Lines(10).Unwrap();
  while true do
    case Lines.Next(var State, var Reader, Input, Limit).Unwrap() of
      when Lines.Step.Field(const Part: array of uint8, _):
        Console.WriteLn(Utf8.Decode(Part).Unwrap());
      when Lines.Step.EndOfStream:
        break;
      when Lines.Step.WouldBlock, Lines.Step.TooLong:
        panic('Unexpected input');
    end case;
  end while;
end program;

```

```text stdout
one
two
```

[Source](../../../../../src/fpas/std/io/streams/delimited.fpas) ·
[Delimiter tests](../../../../../tests/native/io/delimited.fpas)
