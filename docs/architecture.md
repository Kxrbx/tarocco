# Architecture

Native Windows app in Blood 0.0.26, one exe. Window: `pkg/ui` on the main thread. A pool of at most 4 forked engines, one per working thread. Two `std.sync.Channel`s per engine: `contract.Command` in, `contract.Event` out. The window polls every 30 ms only while an engine works.

| Package (`src/`) | Role |
|---|---|
| `contract` | types shared by the engines and the window |
| `net` | WinHTTP by FFI and SSE framing, shared by the engines and MCP HTTP |
| `servers` | MCP client: server definitions, `${VAR}` expansion, stdio and streamable HTTP, tools and calls |
| `skills` | reads `SKILL.md` folders for the user and trusted projects, skill text and `/name` matching |
| `llm` | OpenAI Chat Completions, tool loop, MCP tools and skills, for every provider reached with an API key |
| `claude` | drives the user's official `claude.exe` (stream-json), passing approved servers and skills |
| `tools` | tools for the HTTP providers, permission verdicts, git diff, saved data, DPAPI keys |
| `blocks` | draws messages, markdown, code, tools, permission card, diff review; owns `blocks.Msg` |
| `app` | window, state, sidebar, composer, popups, settings, wiring |

## Conventions
- Pinned to Blood 0.0.26. Prefer Blood's own packages (`md`, `syntax`, `diff`, `ui.kit`...) over new code.
- FFI is provided only in `main` and in tests; every dependency that reaches it needs `allow_ffi: true`.
- Code and interface text in English.
- Every non-trivial rule or parser has a `test`. From `src/`: `blood check`, `blood test`, `blood build app.main -o Tarocco.exe`.

## Security rules
- Model output, tool input, web and file content are untrusted data.
- Keys: DPAPI on disk, never in clear, never in an Event, a log, an error text, a command line or a test. A key goes only to its own provider's host. HTTPS with certificate checks; plain HTTP only for localhost; no key sent across a redirect to another host.
- Tools resolve the real path (`..`, links, junctions, drive and UNC paths) before deciding. Inside the project: reads allowed; writes ask in Manual, are allowed in AcceptEdits, are denied in Plan. Outside it: always ask, reads too. `.git/` and `.env*`: always ask. Shell commands: ask, except in Plan where they are denied. Unknown tool or unreadable input: deny.
- Claude: run the unmodified `claude.exe` with its own permission prompts. Never read its credentials, never capture its sign-in, never pass a bypass flag.
- `OpenLink` opens only http and https. No shell string is ever built from model text except the command the user approved.
- MCP: a project server runs only after the user approved its exact definition (command, arguments, variables, URL, headers, folder). Env values and headers never go in a log, an Event, an error text, a command line or a clear file; HTTPS is required except localhost; no header is sent across a redirect to another host.
- Writes under `.claude` or `.agents` always ask. The `skill` tool never returns a guarded file.
- MCP on Claude: the values travel in the CLI's environment. When a server has env values or headers, the CLI is started with its documented `CLAUDE_CODE_SUBPROCESS_ENV_SCRUB=1`, which removes credential-looking variables (ours end in `_SECRET`) from its shell, hooks and what MCP servers inherit. Side effect: the user's own credential variables (`NPM_TOKEN`, cloud keys; not GitHub tokens) disappear from those commands too. The scrub is the CLI's, matches by name or value shape, and was not run against the real CLI.
- Skills switched off are sent to the CLI as `skillOverrides: off` and `Skill(name)` deny rules for that session only. The CLI's `skillOverrides` does not cover plugin skills.
