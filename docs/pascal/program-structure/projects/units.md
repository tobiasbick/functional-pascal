# Units and visibility

## Programs and units

Save this program as `main.fpas`. Its main block closes with `end; end program;`.

```pascal run
program App;

uses Std.Console as Console;

uses App.Math as Math;

begin
  Console.WriteLn(Math.Label());
end;

end program;

```

After you add the unit below, the program prints one line.

```text stdout
math
```

Save the imported unit as `app/math.fpas` beside `main.fpas`. Units contain
imports and declarations and close with `end unit;`.

```pascal
unit App.Math;

public function Label(): string;
begin
  return 'math';
end function;

end unit;

```

From the directory containing both files, run `fpas build main.fpas ./main`.
Start `./main`.

- User units may use dotted qualified names (`App.Math`), but must not start
  with the reserved `Std` prefix.
  [Namespace policy](../../../specs/std-namespaces.md)
- Use the lowercase name segments joined by `/`. Add `.fpas` for an ordinary unit or `.fpasm` for an [FPASM unit](../compiler/fpasm.md).
  For `unit Example.Math;`, supply exactly one of `example/math.fpas` and `example/math.fpasm`. The compiler rejects
  any other path with `FP3000`. A project also fixes the directory that contains
  the first segment. See [namespaces](projects.md#namespaces).
- In single-file compilation mode, `uses Example.Math as Math;` searches both paths
  relative to the entry program's directory. In project mode,
  user units resolve from the project's [`namespaces`](projects.md#namespaces) and
  its direct `references`.
- Standard units are available in both modes. The compiler loads the SDK's
  `std.workspace` from `std/` beside the compiler (or from `--std-root DIR`) and exposes the public
  units from its `"units"` projects. Only SDK projects can
  import units that are missing from `exports` or belong to SDK projects outside
  the workspace.

## Imports and aliases

- Write one clause per import. Each clause specifies an alias as in
  `uses Qualified.Name as Alias;`.
- Give each alias a name distinct from built-in types and declarations in the
  file. Choose different names for local bindings and parameters.
- Imported symbols are accessed exclusively through `Alias.Name` (and imported
  enum/error variants through `Alias.Type.Variant`).
- Import each unit at most once per file.
- Match the declared unit name, including letter case, in every `uses` clause.
  FPAS checks the name even if another file already imported the unit.
- Circular unit imports are compile-time errors.

## Visibility (`public`)

- Omit `public` on top-level declarations in a `program`. Only units can export declarations.
- Inside a `unit`, all top-level declarations (`type`, `const`, `var`,
  `function`, `procedure`) are **private by default**.
- `library` declarations are always private to their unit and cannot be marked
  `public`; export their `external` routines with `public` instead.
- Prefix each exported declaration or record member with its own `public`.
- A record field or method is private unless its own declaration says `public`.
- All code in the declaring unit or program can access private record members.
- Importers can access only members marked `public`.
- A program and a unit use the same record rule.
- Units initialize once in dependency order before the importing unit or program.

See [projects and workspaces](projects.md) for library membership and
[unit conformance tests](../../../../tests/fpas/compiler/conformance/build/units.fpas) for resolution examples.
