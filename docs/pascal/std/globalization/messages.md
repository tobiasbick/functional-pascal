# Std.Globalization.Messages

Use one `Catalogue` for all translations of a set of stable keys.
Call `Load` once with UTF-8 JSON bytes. It checks every translation before returning the catalogue.
Pass the catalogue, key, [locale](../globalization.md), fallback policy and named arguments to `Render`.
The caller chooses where to display the result.

```pascal run
program DisplayFiles;

uses Std.Console as Console;
uses Std.Globalization as G;
uses Std.Globalization.Messages as Messages;

begin
  const Source: string := '{"files":{"args":{"n":"count"},"translations":' +
    '{"de":{"one":"{n} Datei","other":"{n} Dateien"}}}}';
  const Book: Messages.Catalogue := Messages.Load(Source.ToUtf8Bytes()).Unwrap();
  const Place: G.Locale := G.Resolve('de-DE', G.Fallback.Exact).Unwrap();
  const Result: Messages.Rendered := Messages.Render(
    Book, 'files', Place, G.Fallback.Parents, ['n': Messages.Argument.Count(1234)]
  ).Unwrap();
  Console.WriteLn(Result.Text);
end program;

```

```text stdout
1.234 Dateien
```

## Define a message

Each top-level JSON field names a message. Keep the key stable when the display text changes.
Keys consist of one or more identifiers separated by dots.
An identifier starts with an ASCII letter or underscore. It can then contain ASCII digits too.
Use a single identifier for each argument.

```json
{
  "inbox.files": {
    "args": { "user": "text", "n": "count" },
    "translations": {
      "pl": {
        "one": "{user} — {n} plik",
        "few": "{user} — {n} pliki",
        "many": "{user} — {n} plików",
        "other": "{user} — {n}"
      },
      "und": { "other": "{user} — {n}" }
    }
  }
}
```

Each entry needs exactly two fields.

- `args` declares the same argument types for all translations. Use `{}` for a message without arguments.
  Supply `Argument.Text` for `text` and `Argument.Count` for `count`. At most one count selects the form.
- `translations` maps canonical installed tags to nonempty sets of forms.
  Each set needs `other`. A message with a count can also have `one`, `few` and `many`.

Write `{name}` to insert an argument. Use `{{` and `}}` for literal braces.
A translation can omit or repeat a placeholder. Each call must supply exactly the declared arguments.
Text arguments remain literal, even when they contain braces.

## Select a translation

1. Start at the selected locale tag. `Exact` stops there.
2. With `Parents` or `Root`, remove one trailing subtag at a time until a translation matches.
3. With `Root`, try `und` if the language has no translation.
4. Use the selected translation's [integer plural rule](../globalization.md#numbers-and-plural-forms) and number grouping.
   If a form is missing, use `other` in the same translation.

`Rendered.Tag` and `Rendered.Form` report the actual selection. `Rendered.Text` contains the result.
For the example above, `pl-PL` with `Parents` and 22 selects `pl` and `Few`.
A fallback to `und` uses `Other` and ungrouped digits.

## Limits and errors

| Input or result | Maximum |
| --- | ---: |
| JSON bytes | 1,048,576 |
| Message keys | 1,024 |
| Scalars in a key or argument name | 128 |
| Arguments or translations per key | 32 each |
| Forms per translation | 4 |
| Scalars per template | 4,096 |
| Scalars per rendered message | 65,536 |

`LimitExceeded` reports a size limit. `InvalidJson` carries a zero-based byte offset and includes duplicate JSON keys.
`InvalidEntry` reports a structural error. `InvalidLocale` reports a noncanonical or unavailable tag.
`InvalidTemplate` reports malformed braces or names. `UnknownPlaceholder` identifies an undeclared name.
At display time, distinguish `MissingKey` from `MissingTranslation`.
Check `MissingArgument`, `UnexpectedArgument` and `WrongType` against the shared `args` declaration.

## Source

[Public API](../../../../src/fpas/std/globalization/messages.fpas) ·
[Catalogue reader](../../../../src/fpas/std/globalization/messages/reader.fpas) ·
[Template validation and expansion](../../../../src/fpas/std/globalization/messages/templates.fpas) ·
[Message tests](../../../../tests/fpas/std/globalization/messages.fpas)
