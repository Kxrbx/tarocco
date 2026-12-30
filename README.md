<h1><img src="docs/brand/tarocco-wordmark.svg" alt="Tarocco" width="360"></h1>

A native Windows desktop app for coding agents, written in [Blood](https://blood-lang.org). One window for your threads, whichever service answers. Named after the Sicilian blood orange.

![Main window, light theme, sample data](docs/screens/app-light.png)

> **Status: early development.** Expect rough edges and only open projects you trust. Blood itself is pre-alpha.

## What it does

- Threads grouped by project, with those waiting for your answer on top
- Streamed answers, with the agent's work folded into one line you can open
- Permission requests that show the command or the change, and three modes: manual, accept edits, plan
- MCP servers (local stdio and remote HTTP), with project servers approved before they run and the same permission cards
- Skills for the user and for each trusted project, listed with `/` in the composer and loadable by the model
- Review of changes per file and per hunk, keep or revert
- Light and dark themes, command palette, keyboard shortcuts
- No web view: a single native executable

## Services

| Service | How you connect |
|---|---|
| Claude | Runs the official Claude Code program installed on your PC. You sign in there; Tarocco never sees your credentials |
| OpenCode Go | Your own API key |
| OpenGateway (opengateway.ai) | Your own API key, editable address |
| OpenAI | Your own API key |
| Google Gemini | Your own API key |
| xAI | Your own API key |
| DeepSeek | Your own API key |
| Mistral | Your own API key |
| Groq | Your own API key |
| OpenRouter | Your own API key |

MCP servers and skills work with every service.

Keys are encrypted for your Windows account. Each key is only ever sent to its own provider's address; only Open Gateway takes an address you can edit.

## Build

You need Windows 11 and:

- [Blood](https://blood-lang.org) 0.0.26
- [Git](https://git-scm.com) (Tarocco also uses it to show changes)
- LLVM Clang 16 or later
- Visual Studio C++ Build Tools with a Windows SDK

```powershell
cd src
blood check
blood test
blood build app.main -o Tarocco.exe
```

`Tarocco.exe --demo` opens the window with sample data. How the parts fit together: [docs/architecture.md](docs/architecture.md).

See [ROADMAP.md](ROADMAP.md) for what comes next.

## License

Copyright (C) 2026 Kxrbx

Tarocco is free software under the [GNU General Public License](LICENSE), version 3 or, at your option, any later version. You may use, study, change and share it; if you distribute a modified version, its source must stay available under the same license. It comes with no warranty.

Third-party parts keep their own licenses, listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

The interface is a rewrite in Blood of ideas and values from [assistant-ui](https://github.com/assistant-ui/assistant-ui) (MIT) and [Beautiful UI](https://beautifului.dev) (MIT). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Tarocco is an independent project. It is not affiliated with or endorsed by Anthropic, OpenCode, OpenGateway, assistant-ui or the Blood project. Product names belong to their owners.

The logo lettering is drawn from [Cascadia Code](https://github.com/microsoft/cascadia-code) (SIL Open Font License 1.1).
