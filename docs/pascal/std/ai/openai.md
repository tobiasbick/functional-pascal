# Std.Ai.OpenAi

Use `Std.Ai.OpenAi` to call an OpenAI-compatible HTTP endpoint such as
[llama-server](https://github.com/ggml-org/llama.cpp/blob/master/tools/server/README.md).
Start the server separately. Choose its API root and a model that supports the requested operation.
The client sends text and function calls. It does not process audio.

| Routine | Method and path relative to the API root | Successful result |
| --- | --- | --- |
| `ListModels(Endpoint)` | [GET models](https://developers.openai.com/api/reference/resources/models/methods/list) | Model identifiers in server order |
| `Chat(Endpoint, Input)` | [POST chat/completions](https://developers.openai.com/api/reference/resources/chat/subresources/completions/methods/create) | One `Completion` |
| `StreamChat(Endpoint, Input, Consume)` | POST chat/completions with `stream: true` | One `Completion` after the last event |
| `Embeddings(Endpoint, ModelId, Inputs)` | [POST embeddings](https://developers.openai.com/api/reference/resources/embeddings/methods/create) | One `array of float64` per input |

Each routine returns a `result` with `ApiError` on failure.

## Run the example

The [local chat example](../../../../examples/std/ai/openai.fpas) uses a server without authentication.
For example, start a local chat model with the alias `local` on port 8080.
Replace `model.gguf` with the path to your model.

```sh
llama-server -m model.gguf --host 127.0.0.1 --port 8080 --alias local
```

In another terminal, build the example from the repository root.
Pass the API root to list models. Add a model identifier and a prompt to stream a reply.

```sh
mkdir -p .temp-data/std-examples
bin/fpas build examples/std/ai/openai.fpas .temp-data/std-examples/local-chat
./.temp-data/std-examples/local-chat http://127.0.0.1:8080/v1
./.temp-data/std-examples/local-chat http://127.0.0.1:8080/v1 local "What is 2 + 3?"
```

On Windows, use PowerShell.

```powershell
New-Item -ItemType Directory -Force .temp-data/std-examples
.\bin\fpas.exe build examples/std/ai/openai.fpas .temp-data/std-examples/local-chat.exe
.\.temp-data\std-examples\local-chat.exe http://127.0.0.1:8080/v1
.\.temp-data\std-examples\local-chat.exe http://127.0.0.1:8080/v1 local "What is 2 + 3?"
```

## Requests

For a complete program outside this checkout, save the following code as `main.fpas`.
Use the running server from the example. With the SDK on your path, run `fpas run main.fpas`.

```pascal
program Ask;

uses Std.Ai.OpenAi as OpenAi;
uses Std.Console as Console;

begin
  const Endpoint: OpenAi.Client := OpenAi.Client(BaseUrl := 'http://127.0.0.1:8080/v1');
  const Input: OpenAi.ChatRequest := OpenAi.ChatRequest(
    Model := 'local', Messages := [
      OpenAi.Message.System('Answer in one sentence.'),
      OpenAi.Message.User('Why is the sky blue?')
    ]
  );
  const Answer: OpenAi.Completion := OpenAi.Chat(Endpoint, Input).Unwrap();
  Console.WriteLn(Answer.Content);
end;

end program;

```

Pass a nonempty `Model` and at least one message in chronological order.
The caller stores the conversation. To continue, append `Message.Assistant(Answer.Content, Answer.ToolCalls)`
and the next message to `Input.Messages`.

Omit `Temperature` and `MaxTokens` to use the server defaults.
`Temperature := Some(0.5)` sets the sampling temperature in the range 0 to 2.
`MaxTokens := Some(512)` sends a positive `max_tokens` generation limit.

## Responses

`Completion.Content` holds the assistant text.
`Reasoning` holds the separate `reasoning_content` field when present.
The server controls which fields it emits.
Check `FinishReason` before using a reply. For example, `length` can mean the model used its budget before producing any answer text.
`ToolCalls` holds the requested functions. `Structured` holds a parsed and checked JSON answer when requested.
The client requests one choice and ignores extra metadata.

## Streaming

Pass a function with signature `function(Change: OpenAi.Delta): boolean` to `StreamChat`.
The [example](../../../../examples/std/ai/openai.fpas) prints each `Delta.Text` as it arrives.
The client calls the function serially and waits for it to return.
Return `true` for more events. Return `false` to close the exchange with `ApiError.Stopped`.

| Change | Meaning |
| --- | --- |
| `Delta.Text(Part)` | Append `Part` to the answer text |
| `Delta.Reasoning(Part)` | Append `Part` to the separate reasoning text |
| `Delta.Tool(Index, Id, Name, Arguments)` | Append each fragment to the corresponding field of the call at `Index` |

The client combines fragments by zero-based call index. It accepts a final usage-only event.
The server must send a finish reason and the `[DONE]` event.
The call returns at that event, even when the server keeps the connection open.
Treat each update as provisional. A later event or the final schema check can fail.
To cancel a blocked read, run the call in a [task](../execution/tasks.md), cancel it and join it.

## Tool calls

Supply a `Tool` with a unique `Name`, a `Description` and a JSON Schema for `Parameters`.
Function names and schema names accept 1 to 64 ASCII letters, digits, underscores or hyphens.
`Tool.Strict` requests server-side checking of the parameters.
Use `ToolChoice.Auto`, `Disabled`, `Required` or `Named(Name)` in `ChatRequest.Choice`.
Only `Auto` is valid without tools.

The client returns [function calls](https://developers.openai.com/api/docs/guides/function-calling) to the application.
Check the name against the functions you allow. Parse and validate `Arguments` before executing a function.
Append the assistant turn once. Append a `Message.Tool` for each call with its original `Id`.

This example offers a fixed status lookup. The server must support named function calls.

```pascal
program ToolTurn;

uses Std.Ai.OpenAi as OpenAi;
uses Std.Console as Console;
uses Std.Text.Json.Schema as Schema;

begin
  const Endpoint: OpenAi.Client := OpenAi.Client(BaseUrl := 'http://127.0.0.1:8080/v1');
  const Params: Schema.SchemaDocument := Schema.ParseDocument(
    '{"type":"object","additionalProperties":false}'.ToUtf8Bytes()
  ).Unwrap();
  const Tool: OpenAi.Tool := OpenAi.Tool(
    Name := 'status', Description := 'Read the job status.', Parameters := Params
  );
  const Input: OpenAi.ChatRequest := OpenAi.ChatRequest(
    Model := 'local', Messages := [OpenAi.Message.User('Check the job status.')],
    Tools := [Tool], Choice := OpenAi.ToolChoice.Named('status')
  );
  const Reply: OpenAi.Completion := OpenAi.Chat(Endpoint, Input).Unwrap();
  const Check: Schema.CompiledSchema := Schema.Compile(Params, Schema.DefaultOptions()).Unwrap();
  var Turns: array of OpenAi.Message := Input.Messages + [
    OpenAi.Message.Assistant(Reply.Content, Reply.ToolCalls)
  ];
  for Call: OpenAi.ToolCall in Reply.ToolCalls do
    const Validation: result of (Schema.ValidationReport, Schema.SchemaError) := Schema.ValidateBytes(
      Check, Call.Arguments.ToUtf8Bytes()
    );
    if (Call.Name <> Tool.Name) or not Validation.IsOk() or not Validation.Unwrap().Valid then
      panic('Unexpected tool call');
    end if;

    Turns := Turns + [OpenAi.Message.Tool(Call.Id, 'complete')];
  end for;

  if Reply.ToolCalls.Length() > 0 then
    const Next: OpenAi.ChatRequest := OpenAi.ChatRequest(Model := Input.Model, Messages := Turns);
    Console.WriteLn(OpenAi.Chat(Endpoint, Next).Unwrap().Content);
  else
    Console.WriteLn(Reply.Content);
  end if;
end;

end program;

```

## Structured output

`ResponseFormat.Text` is the default.
For `ResponseFormat.JsonObject`, ask the model for JSON in the prompt.
The client checks that the result is an object.
For [structured output](https://developers.openai.com/api/docs/guides/structured-outputs),
use `ResponseFormat.JsonSchema(Name, Definition)`. Supply an object schema document from
[`Schema.ParseDocument` or `Builder.Build`](../text/json/schema.md).
The client compiles the schema before sending it and requests strict output.
The server can support a subset of the local schema dialect.

```pascal
program CheckedAnswer;

uses Std.Ai.OpenAi as OpenAi;
uses Std.Console as Console;
uses Std.Text.Json as Json;
uses Std.Text.Json.Schema as Schema;

begin
  const Endpoint: OpenAi.Client := OpenAi.Client(BaseUrl := 'http://127.0.0.1:8080/v1');
  const Definition: Schema.SchemaDocument := Schema.ParseDocument(
    ('{"type":"object","properties":{"answer":{"type":"integer"}},' +
      '"required":["answer"],"additionalProperties":false}').ToUtf8Bytes()
  ).Unwrap();
  const Input: OpenAi.ChatRequest := OpenAi.ChatRequest(
    Model := 'local', Messages := [OpenAi.Message.User('What is 2 + 3?')],
    Format := OpenAi.ResponseFormat.JsonSchema('sum', Definition)
  );
  const Answer: OpenAi.Completion := OpenAi.Chat(Endpoint, Input).Unwrap();
  Console.WriteLn(Json.Serialize(Answer.Structured.Unwrap()));
end;

end program;

```

For either JSON format, the client checks the complete text after `stop`.
A tool turn has no structured answer. Other termination reasons fail the output check.

## Embeddings

Select an embedding model and configure the server for pooled embeddings.
Supply one or more nonempty strings. The client requests floating-point vectors.
It checks the number, width and indices of the returned vectors, then restores input order.

```pascal
program Embed;

uses Std.Ai.OpenAi as OpenAi;
uses Std.Console as Console;

begin
  const Endpoint: OpenAi.Client := OpenAi.Client(BaseUrl := 'http://127.0.0.1:8080/v1');
  const Vectors: array of array of float64 := OpenAi.Embeddings(
    Endpoint, 'encoder', ['blue', 'green']
  ).Unwrap();
  Console.WriteLn(Vectors[0].Length());
end;

end program;

```

## Connections and limits

Set `Client.BaseUrl` to an absolute HTTP or HTTPS API root, including the version path.
A trailing slash is optional. Omit user information, the query and the fragment.
The client appends the operation path. It opens a new connection per call and follows no redirects.
The client owns no persistent connections or tasks.

Omit `ApiKey` for anonymous access. Set `ApiKey := Some(Token)` to send a Bearer token.
Supply a nonempty token of visible ASCII characters without spaces. Use HTTPS for remote endpoints.
The library reads no environment variables. Keep credentials and prompts out of logs.

| Client setting | Default | Scope |
| --- | --- | --- |
| `IdleTimeoutMs` | 120000 | Milliseconds between successful transfers |
| `TimeoutMs` | 300000 | Milliseconds for the entire [HTTP exchange](../net/http.md#limits-and-redirects) |
| `MaxResponseBytes` | 16777216 | Total body bytes, including [event framing](../net/http/sse.md) |

Use positive limits. The body limit cannot exceed [`Std.Bytes.MaxLength`](../bytes.md).
The event reader accepts up to 65536 bytes per line and 1048576 joined data bytes per event.
Streaming combines fragments as they arrive. It retains the answer for the final `Completion`.
Memory use grows with the answer.

## Errors

Use `case` on the result to handle failures. Errors omit prompts, credentials and response bodies.

| `ApiError` variant | Meaning |
| --- | --- |
| `InvalidClient`, `InvalidRequest`, `InvalidSchema` | Invalid settings, request values or schema |
| `Transport(Cause)` | [HTTP failure](../net/http.md), including a timeout or body limit |
| `Status(Code)` | HTTP status outside 200 through 299 |
| `ServerError`, `Refused` | Error inside a successful HTTP response, or explicit refusal |
| `InvalidResponse` | Malformed JSON or an unexpected response shape |
| `InvalidOutput` | Incomplete or invalid structured answer |
| `Event(Cause)`, `IncompleteStream` | Malformed event data, event limit or missing stream terminator |
| `Stopped` | The consumer returned `false` |

## Verification

Run `bin/fpas test --filter Std.Ai.OpenAi tests/fpas/std/net-tests.fpasproj`.
The tests use ephemeral loopback ports and synthetic data. They require no model or external account.

- [Test project](../../../../tests/fpas/std/net-tests.fpasproj) and [wire fixtures](../../../../tests/fpas/std/ai/openai/peer.fpas)
- [Model, embedding and HTTP tests](../../../../tests/fpas/std/ai/openai/client.fpas)
- [Conversation, tool and schema tests](../../../../tests/fpas/std/ai/openai/chat.fpas)
- [Stream, timeout and cancellation tests](../../../../tests/fpas/std/ai/openai/stream.fpas)

## Source

- [Public interface](../../../../src/fpas/std/ai/openai.fpas) and [export list](../../../../src/fpas/std/core.fpasproj)
- [Protocol types](../../../../src/fpas/std/ai/openai/model.fpas) and [request encoding](../../../../src/fpas/std/ai/openai/requests.fpas)
- [HTTP transport](../../../../src/fpas/std/ai/openai/transport.fpas) and [event processing](../../../../src/fpas/std/ai/openai/stream.fpas)
- [Response fields and vectors](../../../../src/fpas/std/ai/openai/responses.fpas)
- [Choice decoding](../../../../src/fpas/std/ai/openai/choices.fpas) and [answer assembly](../../../../src/fpas/std/ai/openai/answers.fpas)
