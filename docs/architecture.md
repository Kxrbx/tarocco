# Architecture

Native Windows app in Blood 0.0.26, one exe. Window: `pkg/ui` on the main thread. One forked engine per open thread. Two `std.sync.Channel`s per engine: `contract.Command` in, `contract.Event` out. The window polls every 30 ms only while an engine works.

| Package (`src/`) | Role |
|---|---|
| `contract` | types shared by the engines and the window |
| `llm` | WinHTTP by FFI, SSE, OpenAI Chat Completions, tool loop: OpenCode Go and Open Gateway |
| `claude` | drives the user's official `claude.exe` (stream-json) |
| `tools` | tools for the HTTP providers, permission verdicts, git diff, saved data, DPAPI keys |
| `blocks` | draws messages, markdown, code, tools, permission card, diff review; owns `blocks.Msg` |
| `app` | window, state, sidebar, composer, popups, settings, wiring |

## Conventions
- Pinned to Blood 0.0.26. Prefer Blood's own packages (`md`, `syntax`, `diff`, `ui.kit`...) over new code.
- FFI is provided only in `main` and in tests; every dependency that reaches it needs `allow_ffi: true`.
- Code in English, interface text in French.
- Every non-trivial rule or parser has a `test`. From `src/`: `blood check`, `blood test`, `blood build app.main -o Tarocco.exe`.

## Security rules
- Model output, tool input, web and file content are untrusted data.
- Keys: DPAPI on disk, never in clear, never in an Event, a log, an error text, a command line or a test. A key goes only to its own provider's host. HTTPS with certificate checks; plain HTTP only for localhost; no key sent across a redirect to another host.
- Tools resolve the real path (`..`, links, junctions, drive and UNC paths) before deciding. Inside the project: reads allowed; writes ask in Manual, are allowed in AcceptEdits, are denied in Plan. Outside it: always ask, reads too. `.git/` and `.env*`: always ask. Shell commands: ask, except in Plan where they are denied. Unknown tool or unreadable input: deny.
- Claude: run the unmodified `claude.exe` with its own permission prompts. Never read its credentials, never capture its sign-in, never pass a bypass flag.
- `OpenLink` opens only http and https. No shell string is ever built from model text except the command the user approved.
