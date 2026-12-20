# Collections and strings

## Arrays (`array of T`)

[Arrays](arrays.md) store elements in index order. Read or replace an element by index.

### Native array factories

[Array factories](arrays.md#array-factories) fill an array with a value or generate each element by index.

## Dictionaries (`dict of K to V`)

[Dictionaries](dictionaries.md) associate keys with values and preserve insertion order.

## Strings (`string`)

[Strings](strings.md) store immutable UTF-8 text. String indices count Unicode scalars.

The [standard collection units](../../std/collections/README.md) provide queues, maps, sets, trees, and array algorithms.

[Types](README.md)

## Look up several keys

The array determines the search order. Check membership before you read a value.

```pascal run
program Lookup;

uses Std.Console as Console;

begin
  const Names: array of string := ['blue', 'green', 'red'];
  const Codes: dict of string to string := ['red': 'R', 'blue': 'B'];
  for Name: string in Names do
    if Name in Codes then
      Console.WriteLn(Codes[Name]);
    end if;
  end for;
end;

end program;

```

```text stdout
B
R
```
