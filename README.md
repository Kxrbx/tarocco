<h1>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/brand/wordmark-a-dark.svg">
    <img src="docs/brand/wordmark-a-light.svg" alt="Tarocco" width="360">
  </picture>
</h1>

A native Windows desktop app for coding agents, written in [Blood](https://blood-lang.org). One window for your threads, whichever service answers. Named after the Sicilian blood orange.

![Main window, light theme, sample data](docs/screens/app-light.png)

> **Status: early development.** The source code is not here yet. The first version runs, a review found security defects in it, and the code will be published once they are fixed and checked again. Blood itself is pre-alpha.

## What it does

- Threads grouped by project, with those waiting for your answer on top
- Streamed answers, with the agent's work folded into one line you can open
- Permission requests that show the command or the change, and three modes: manual, accept edits, plan
- Review of changes per file and per hunk, keep or revert
- Light and dark themes, command palette, keyboard shortcuts
- No web view: a single native executable

The interface is in French for now.

## Services

| Service | How you connect |
|---|---|
| Claude | Runs the official Claude Code program installed on your PC. You sign in there; Tarocco never sees your credentials |
| OpenCode Go | Your own API key |
| OpenGateway (opengateway.ai) | Your own API key, editable address |

Keys are encrypted for your Windows account.

See [ROADMAP.md](ROADMAP.md) for what comes next.

## License

Copyright (C) 2026 Kxrbx

Tarocco is free software under the [GNU General Public License](LICENSE), version 3 or, at your option, any later version. You may use, study, change and share it; if you distribute a modified version, its source must stay available under the same license. It comes with no warranty.

Third-party parts keep their own licenses, listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

The interface is a rewrite in Blood of ideas and values from [assistant-ui](https://github.com/assistant-ui/assistant-ui) (MIT). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Tarocco is an independent project. It is not affiliated with or endorsed by Anthropic, OpenCode, OpenGateway, assistant-ui or the Blood project. Product names belong to their owners.

The logo lettering is drawn from [Cascadia Code](https://github.com/microsoft/cascadia-code) (SIL Open Font License 1.1).
