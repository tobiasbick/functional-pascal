# Std.Net.Uri

Use `Parse` for an absolute URI or a relative reference. It validates
[RFC 3986](https://www.rfc-editor.org/rfc/rfc3986) syntax and retains the
original spelling. Use `Format` to write the parsed value.

| Field | Contents |
| --- | --- |
| `Scheme` | Optional scheme before the first colon |
| `Origin` | Optional authority with user information, host, and port |
| `Path` | Path, including any leading and trailing slashes |
| `Query` | Optional query without the question mark |
| `Fragment` | Optional fragment without the hash sign |

The authority holds the port as decimal text to preserve its spelling.
Convert it to the transport's port type before opening a socket. The
`IpLiteral` field identifies a bracketed IPv6 or IPvFuture host. `Host`
contains just the text inside the brackets. A present but empty query,
fragment, authority, or port is distinct from an absent one.

## Resolve a relative reference

Use an absolute base URI and a parsed reference. `Resolve` combines their
components and removes literal dot segments during the path merge. It
keeps percent-encoded segments and repeated slashes. Query and fragment
text remain separate from the path.

For path operations alone, use `Std.Net.Uri.Paths`.
`Merge(BasePath, HasAuthority, Path)` appends a relative path to the directory of `BasePath`.
If the base has an authority and an empty path, the directory is `/`.
Call `RemoveDots` on the merged path to remove literal `.` and `..` segments.

```pascal run
program ResolveUri;

uses Std.Console as Console;
uses Std.Net.Uri as Uri;

begin
  const Base: Uri.Reference := Uri.Parse('https://example.test/a/b/index?old').Unwrap();
  const Link: Uri.Reference := Uri.Parse('../image%20one?q=small#preview').Unwrap();
  const Target: Uri.Reference := Uri.Resolve(Base, Link).Unwrap();
  Console.WriteLn(Uri.Format(Target));
end;

end program;

```

```text stdout
https://example.test/a/image%20one?q=small#preview
```

## Percent encoding

Use `EncodeComponent` on new component text. It writes UTF-8 bytes as
uppercase percent escapes and keeps ASCII letters, digits, and `-._~`.
Use `DecodeComponent` on one component after parsing. It decodes one
layer of escapes and validates the resulting UTF-8. A plus sign stays a
plus sign.

Parse accepts ASCII URI text. Encode Unicode component text before
adding it to a URI. The parser applies generic URI syntax. An HTTP
caller still checks that the scheme, host, and numeric port meet its
protocol requirements.

## Check a component

Use `Std.Net.Uri.Syntax` to validate individual parts of a URI.
`Scheme` takes the scheme without the colon. `Ipv4` checks four decimal octets.
`IpLiteral` takes an IPv6 or IPvFuture address without brackets.

`Component(Text, Extras)` accepts unreserved characters, sub-delimiters and percent escapes.
Pass the additional delimiter bytes for that component in `Extras`.
Each percent sign must have two hexadecimal digits after it.

## Tests

Tests cover the reference-resolution examples from RFC 3986, rootless paths,
repeated separators, escaped delimiters, empty components, IPv6 literals, and invalid input.

[URI tests](../../../../tests/fpas/std/net/uri.fpas)

## Source

- [Public API](../../../../src/fpas/std/net/uri.fpas)
- [Component syntax](../../../../src/fpas/std/net/uri/syntax.fpas)
- [Path resolution](../../../../src/fpas/std/net/uri/paths.fpas)
