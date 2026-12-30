# Std.Encoding.Xml

`Std.Encoding.Xml` reads and writes UTF-8 XML 1.0 Fifth Edition documents with Namespaces in XML 1.0.
The unit provides a chunked streaming event reader, a one-shot reader, a streaming event writer, and a one-shot event writer.

## Core types

- `ExpandedName` holds `NamespaceUri`, `LocalName`, and `Prefix`.
- `Attribute` holds `Name: ExpandedName` and `Value: string`.
- `NamespaceDecl` holds `Prefix` and `Uri`.
- `Event` represents `StartElement`, `EndElement`, `Text`, `Comment`, and `ProcessingInstruction`.
- `Limits` configures `MaxInputBytes`, `MaxDepth`, `MaxAttributes`, `MaxTextBytes`, `MaxNameBytes`, `MaxEvents`, and `MaxOutputBytes`.
- `ReadOptions` and `WriteOptions` wrap `Budget: Limits`.
- `XmlError` reports `Malformed`, `LimitExceeded`, `Unsupported`, and `Closed` with `Offset`, `Line`, `Column`, and `Message`.

Use `DefaultLimits()`, `DefaultReadOptions()`, and `DefaultWriteOptions()` to obtain positive default budgets.

## Read XML events

1. Call `ReadEvents(Input, Options)` to parse a complete UTF-8 byte array.
2. For streaming input, call `NewReader(Options)`.
3. Pass each UTF-8 chunk to `Feed(var R, Chunk)` and process returned events in order.
4. Call `FinishReader(var R)` once to validate end-of-document invariants.

The reader tracks absolute byte offset (0-based), line (1-based), and column (1-based) across chunk boundaries.
It handles split tags, entities, numeric character references, CDATA sections, multi-byte UTF-8 sequences, `\r\n` pairs, XML declarations, comments, and processing instructions.

The reader enforces these rules before expanding or allocating content:

- Rejects `<!DOCTYPE`, `<!ENTITY`, `<!ELEMENT`, `<!ATTLIST`, `<!NOTATION`, and other markup declarations.
- Rejects non-UTF-8 encodings and XML versions other than `1.0`.
- Rejects invalid UTF-8 sequences and disallowed XML 1.0 characters.
- Rejects unknown entities, invalid character references, `--` or trailing `-` in comments, and `]]>` in ordinary text.
- Rejects duplicate raw attributes and duplicate expanded attributes.
- Rejects undeclared prefixes, `xmlns:p=""`, reserved prefix misuse, mismatched closing tags, missing roots, extra roots, and non-whitespace text outside the root element.
- Pre-binds `xml` to `http://www.w3.org/XML/1998/namespace` and does not apply the default namespace to unprefixed attributes.

## Write XML events

1. Call `WriteEvents(Events, Options)` to serialize an event array to UTF-8 bytes.
2. For streaming output, call `NewWriter(Options)`.
3. Call `StartElement`, `EndElement`, `Text`, `Comment`, and `ProcessingInstruction` in document order.
4. Call `FinishWriter(W)` to retrieve the serialized UTF-8 byte array.

`WriteEvents` checks each opening name against the namespace bindings on that element.
The closing prefix, local name and namespace URI must match the innermost open element.
A mismatch returns `XmlError.Malformed`. The streaming call `EndElement` uses the stored name.

The writer escapes `&`, `<`, `>`, and `\r` in element text.
It escapes `&`, `<`, `>`, `"`, `\t`, `\n`, and `\r` in attribute and namespace values.
If a writer call fails, the writer state remains unchanged.

## Source and tests

- [Facade unit](../../../../src/fpas/std/encoding/xml.fpas)
- [Types and name validation](../../../../src/fpas/std/encoding/xml/names.fpas)
- [Streaming event reader](../../../../src/fpas/std/encoding/xml/reader.fpas)
- [Streaming event writer](../../../../src/fpas/std/encoding/xml/writer.fpas)
- [XML reader and writer tests](../../../../tests/fpas/std/encoding/xml.fpas)
