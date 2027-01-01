# Std.Functional.Memo

Import with `uses Std.Functional.Memo as Memo;`.

Use `GetOrCompute(var Table, Key, Compute)` to reuse successful results of a deterministic function.
The caller supplies a [dictionary](../collections/dictionaries.md) from an `Equatable` key `K` to a value `V`.
`Compute(Key)` returns a [result](../../language/error-handling/option-result.md) with value `V` or error `E`.

| Lookup | Return value | Change to `Table` |
| --- | --- | --- |
| Key present | `Ok` with the stored value | None. The callback does not run. |
| Key absent and the callback succeeds | `Ok` with the computed value | Store the value, including `None` for an optional value. |
| Key absent and the callback fails | The original error | None. The next lookup retries. |

Include every input that can change the answer in the key. Use separate tables for different computations.
The callback runs synchronously once per miss. Keep the table private to the caller during the call.
Use `Dictionaries.Remove` to invalidate a key. Replace the table with `[:]` to start over.
Entries have no expiry or size limit. Choose a table lifetime that bounds the number of keys.

## Example

```pascal run
program ReuseLetter;

uses Std.Console as Console;
uses Std.Functional.Memo as Memo;

type Problem = error
  OutsideAlphabet(Code: int64);
end error;

function Letter(Code: int64): result of (string, Problem);
begin
  if (Code < 65) or (Code > 90) then
    return Error(Problem.OutsideAlphabet(Code));
  end if;

  return Ok(string.FromCodePoint(Code));
end function;

begin
  var Letters: dict of int64 to string := [:];
  Console.WriteLn(Memo.GetOrCompute(var Letters, 65, Letter).Unwrap());
  Console.WriteLn(Memo.GetOrCompute(var Letters, 65, Letter).Unwrap());
end;

end program;

```

```text stdout
A
A
```

The [memoization tests](../../../../tests/fpas/std/functional/memo.fpas) check callback counts,
independent tables, invalidation, retries and optional values.

Source [Std.Functional.Memo](../../../../src/fpas/std/functional/memo.fpas).
