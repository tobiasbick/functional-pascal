# Comments and lexical rules

## Source encoding

- Source files must be valid UTF-8. Invalid UTF-8 sequences and UTF-16
  surrogates are lexical errors (`FP1101`).
- An optional leading UTF-8 BOM (`U+FEFF`) is skipped as trivia.

## Identifiers

- Start an identifier with an ASCII letter or `_`. Use ASCII letters, digits and `_` for the other characters.
- A standalone `_` represents the pattern wildcard.
- Identifiers and keywords are case-sensitive. `Total`, `total`, and `TOTAL`
  can name three different symbols.

The [identifier tests](../../../../tests/fpas/compiler/unit/identifiers.fpas) compare scanner and diagnostic byte ranges.

## Comments

- Line comments begin with `//` and continue to LF, CRLF, CR, or end of input.
- Brace comments (`{ ... }`), parenthesis-star comments (`(* ... *)`), and
  Pascal-style directives (`{$...}`) are rejected by the lexer.
- Use [target directives](target-directives.md) for conditional source selection.

## String literals and character codes

Use [string interpolation](interpolation.md) to embed expressions in a string.

Use `+` between single-quoted strings and decimal Unicode character codes.
The compiler combines constant text at compile time.

```pascal fragment=declarations
const Greeting: string := 'Hello' + #13 + #10 + 'World';
const Quote: string := 'It''s valid';
const Symbols: string := #8_364 + ' and ' + #128512; // '€ and 😀'
```

- Single-quoted strings may span multiple lines. Double an apostrophe (`''`) for
  a literal `'`. Unterminated strings fail with `FP1102`.
- Character codes `#<decimal_digits>` accept single `_` separators between
  digits and denote one Unicode scalar in `0..1114111`, excluding surrogates
  `55296..57343`.
- You must write `+` even across line breaks and comments. Use a comma between separate call arguments.

## Number literals

- Decimal integer: `0`, `1_000_000`.
- Hexadecimal integer: `$FF`, `$FFFF_FFFF_FFFF_FFFF`.
- Fractional literal: `3.14`, `0.5`, `1_000.25e-2`, `2.0E+4`. Digits are
  required on both sides of `.`, and `_` may separate adjacent digits only.

The [lexer tests](../../../../tests/fpas/compiler/conformance/language/lexical.fpas) check reserved names and unexpected characters.
See [literal typing](primitive-types.md#literal-typing) for type selection and range checks.

## Join literals with `+`

The two `+` operators join three values. The character code supplies the space.

```pascal run
program Greeting;

uses Std.Console as Console;

begin
  const Message: string := 'Good' + #32 + // space
    'morning';
  Console.WriteLn(Message);
end program;

```

```text stdout
Good morning
```
