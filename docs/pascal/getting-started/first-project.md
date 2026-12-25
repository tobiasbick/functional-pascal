# Test and debug a receipt

Use the directory from the [receipt exercise](first-program.md) or start in an empty directory with `fpas` on your `PATH`.
Create the `shop` and `tests` directories. Run all commands from their parent directory.
The completed project has this layout.

```text
main.fpas
receipt.fpasproj
receipt-tests.fpasproj
shop/
  prices.fpas
  prices.fpasproj
tests/
  prices.fpas
```

## Share the calculation

Save this unit as `shop/prices.fpas`. The public function accepts the same inputs as the last exercise.
The postcondition checks when a result must be present.

```pascal
unit Shop.Prices;

// Return the total in cents for the given number of items.
// Return None for a negative quantity or a negative unit price.
public function Total(Count: int64; Cents: int64): option of int64;
requires (Count <= 1000) and (Cents <= 1000000);
ensures (Amount: option of int64): (Amount is Some(_)) = ((Count >= 0) and (Cents >= 0));
begin
  if (Count < 0) or (Cents < 0) then
    return None;
  end if;

  return Some(Count * Cents);
end function;

end unit;

```

Save the [unit project](../program-structure/projects/projects.md) as `shop/prices.fpasproj`.
Paths in each manifest start at its directory. `root` selects the parent of `shop/`.
The project owns the [namespace](../program-structure/projects/projects.md#namespaces) `Shop` and exports one unit.

```json
{
  "version": 1,
  "name": "prices",
  "kind": "units",
  "root": "..",
  "namespaces": ["Shop"],
  "exports": ["Shop.Prices"]
}
```

## Run the application

Save this program as `main.fpas`. The alias `Prices` selects the imported unit.

```pascal run
program Receipt;

uses Std.Console as Console;
uses Std.Text.Format as Format;

uses Shop.Prices as Prices;

begin
  case Prices.Total(3, 40) of
    when Some(const Amount: int64):
      Console.WriteLn(Format.Int64(Amount, Format.Radix.Decimal));
    when None:
      Console.WriteLn('invalid order');
  end case;
end;

end program;

```

```text stdout
120
```

Save the program project as `receipt.fpasproj`.

```json
{
  "version": 1,
  "name": "receipt",
  "kind": "program",
  "entry": "main.fpas",
  "references": ["shop/prices.fpasproj"]
}
```

Run `fpas run receipt.fpasproj`. Check that the program prints `120`.

## Test the unit

Save the following tests as `tests/prices.fpas`. Put the expected value first in `Assert.Equal`.
The first test requires a value. The second checks absence directly.

```pascal test
unit Tests.Prices;

uses Std.Test as Test;
uses Std.Test.Assert as Assert;

uses Shop.Prices as Prices;

@Test.Fact('Multiply count by price')
procedure ThreeItems();
begin
  Assert.Equal(120, Prices.Total(3, 40).Unwrap());
end procedure;

@Test.Fact('Reject negative counts')
procedure NegativeCount();
begin
  Assert.IsNone(Prices.Total(-1, 40));
end procedure;

end unit;

```

Save the test project as `receipt-tests.fpasproj`. Both projects reference the same unit.

```json
{
  "version": 1,
  "name": "receipt-tests",
  "kind": "tests",
  "namespaces": ["Tests"],
  "references": ["shop/prices.fpasproj"]
}
```

Run `fpas test receipt-tests.fpasproj`. Check that both tests pass.

## Find an incorrect total

1. In `shop/prices.fpas`, change `Count * Cents` to `Count + Cents`.
2. Run the tests again. The first test expects 120 but gets 43. The second still passes.
3. Set a breakpoint on the return statement. Adjust line 13 if you changed the spacing.

```sh
fpas debug receipt.fpasproj --json --command "break prices.fpas:13" --command continue --command locals
```

4. In the [`locals` event](../program-structure/cli/debugging.md#reading-events), check that `Count` is `"3"` and `Cents` is `"40"`.
5. The inputs are correct. Restore multiplication on that line.
6. Run `fpas test receipt-tests.fpasproj` and `fpas run receipt.fpasproj` again.

The postcondition checks presence. The numerical test also checks the calculation.
Add a test for zero items. Expect a present value of zero.

See [test projects](../program-structure/cli/testing.md), [debugger commands](../program-structure/cli/debugging.md#commands)
and [more examples](../examples/README.md).
