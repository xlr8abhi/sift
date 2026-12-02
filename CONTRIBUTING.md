# Contributing to sift

Thanks for considering contributing to **sift**!

Before opening an issue or pull request, please read:

- **[ABOUT.md](ABOUT.md)** — the purpose, target workflow, and rules every change is judged against (native C++20/Qt Widgets only, fast, small, local-first, keyboard-first, zero bloat).
- **[DEVELOPING.md](DEVELOPING.md)** — architecture map, styling/theme rules, performance traps to avoid, and the pre-release checklist.

## Ground Rules

1. **Keep it native and dependency-light.** C++20, Qt 6 (`Widgets`, `Network`), and `zlib` only. No QML, no web engines, no Electron, no telemetry.
2. **Every feature should save steps.** Avoid speculative options or UI clutter.
3. **Test across themes and font sizes.** Verify changes in a dark theme, a light theme, and the system theme (`Alt+T`).
4. **Keep user data compatible.** History, bookmarks, and session files are plain local files — never break loading older files.

## Submitting Changes

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

Verify there are no new compiler warnings, update [DEVELOPING.md](DEVELOPING.md) / [README.md](README.md) if you add a shortcut or file, and open a pull request with a short summary of what changed and why.
