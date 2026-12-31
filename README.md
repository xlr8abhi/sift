# sift

<p align="center">
  <img src="data/sift.svg" alt="sift logo" width="128" height="128">
</p>

<p align="center">
  <strong>A fast, native, buttery-smooth API client for Linux.</strong><br>
  Built with C++20 and Qt 6 Widgets. No accounts, no cloud, no telemetry, no Electron bloat.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-20-blue.svg" alt="C++20">
  <img src="https://img.shields.io/badge/Qt-6.x-green.svg" alt="Qt 6">
  <img src="https://img.shields.io/badge/Platform-Linux-orange.svg" alt="Linux">
  <img src="https://img.shields.io/badge/RAM-~35MB-brightgreen.svg" alt="Lightweight">
  <img src="https://img.shields.io/badge/Telemetry-Zero-red.svg" alt="Zero Telemetry">
</p>

---

## Screenshots

<p align="center">
  <img src="data/screenshots/history-search.png" alt="Request history and search inside a JSON response" width="100%">
</p>

| Tabs | Settings and query params | Theme picker |
|:---:|:---:|:---:|
| <img src="data/screenshots/tabs.png" alt="Tab list with a JSON response" width="270"> | <img src="data/screenshots/settings-params.png" alt="Appearance settings beside query parameters" width="270"> | <img src="data/screenshots/theme-picker.png" alt="Searchable theme picker with preview" width="270"> |

---

## Why sift?

Most modern API clients (Postman, Insomnia, HTTPie Desktop) are heavy Electron applications bundled with full Chromium runtimes and Node.js. They take seconds to launch, consume hundreds of megabytes of RAM, enforce account logins, sync your private data to proprietary clouds, and stutter during layout or scrolling on large responses.

**sift** is designed for developers who want the speed, privacy, and honesty of `curl` combined with the comfort and polish of a native desktop interface:

- **Instant Startup:** Launches in ~10 milliseconds and idles at ~35 MB RAM.
- **Pure Native Speed:** Zero web views, zero DOM overhead, zero JavaScript garbage collection pauses. 144+ FPS smooth rendering.
- **Local & Private:** Everything is stored as human-readable plain files on your own disk (`~/.local/share/sift/`). No telemetry, no network calls other than the requests you send.
- **cURL-First Workflow:** Paste cURL commands directly into the URL bar to auto-populate the request, and copy back out at any time.

| | **sift** | **Postman / HTTPie Desktop** |
| --- | --- | --- |
| **Stack** | Native C++20 + Qt 6 Widgets | Electron (Chromium + Node.js) |
| **Startup** | ~10 ms | Several seconds |
| **Memory (idle)** | ~35 MB | Hundreds of MB |
| **Account / Cloud** | None — 100% local files | Sign-in & cloud sync |
| **Telemetry** | Zero | Built-in |
| **Large minified payloads** | Viewport-sliced, smooth 1.4M+ char scroll & zoom | Often stutters or lags |
| **JSON key order** | Preserves exact server key order | May re-sort or alter numbers |
| **Theming** | System KDE palette + 60+ NvChad (`base46`) themes | Basic Light / Dark |

---

## Features

### 🚀 Fast & Fluid Interaction
- **2D Smooth Kinetic Scrolling:** Real-physics momentum glide for both vertical (up/down) and horizontal (left/right) scrolling.
- **Slippery Scrolling Settings:** Choose your preferred momentum glide from **1x** (standard decay) up to **7x** (ultra-slick coasting) in the Settings panel.
- **Zero-Lag Raw Tab Zoom:** Intelligent line chunking and cached layout metrics allow instantaneous `Ctrl + Mouse Wheel` zooming (~0.25 ms per tick), even on multi-megabyte single-line minified payloads.
- **Smart Navigation:** Standard code-editor navigation for `Home` / `End` (`Fn + Left/Right`) and document-level navigation with `Ctrl + Home/End`.

### ⚡ Requests & Responses
- **Auto-Decompression:** Transparent handling of `gzip` and `deflate` responses via native `QNetworkAccessManager` and zlib decompression fallback.
- **Multiple Response Views:**
  - **Pretty:** JSON formatting preserving exact server key ordering and number representations, with folding, item counts, indent guides, and instant JSON path copying (`Ctrl+Alt+C`).
  - **Raw:** High-performance unformatted text view.
  - **Headers:** Clean two-column table view and raw HTTP headers with quick filtering, plus a **Redirects** section showing intermediate hops (`301/302 → Location`) and `Set-Cookie` headers when a request bounces.
  - **Render:** Fast CSS2-compatible HTML/XML preview with background asset fetching.
- **Save Response to Disk (`Ctrl+S`):** Save raw or formatted JSON/HTML/XML/JS/CSS responses straight to disk in a frameless dialog, remembering your last folder and `Raw` preference (with automatic `_raw` naming and inline overwrite confirmation).
- **Instant Search:** Full-text `Ctrl+F` search across responses with instant highlight match stepping (`Enter` / `Shift+Enter`).
- **Pane Zoom:** Double-tap `Ctrl` (`Ctrl+Ctrl`) to maximize the Request pane, double-tap `Alt` (`Alt+Alt`) to maximize the Response pane, or use the corner zoom buttons.
- **Flexible Layout:** Toggle between stacked and side-by-side request/response panes (`Ctrl+\`).
- **Word Wrap:** Instant toggle with `Alt+Z`.
- **Bookmarks & History:** Automatic request history (`Ctrl+H`) and custom-labeled bookmarks (`Ctrl+D` / `Ctrl+Shift+B`), all stored locally as plain JSON.
- **Persistent Cookies (`Ctrl+K`):** One shared cookie jar stored in `~/.local/share/sift/cookies.json` across all tabs (including session cookies), with collapsible domain groups (merging `.domain` and `domain`), active-site pinning, `All | This site | Session` filter chips, per-site clear, add/edit/delete dialog (with multiline JWT editor), automatic `Cookie:` preview, and Netscape `curl -b <file>` import.
- **Multipart File Uploads:** `multipart/form-data` body type (`-F` / `--form` / `--form-string` cURL import, HTTP/cURL Preview, persisted in history/bookmarks/sessions) with text and file rows matching `Form`'s exact row height, column widths, and padding; auto-appending dashed row with embedded dual Text/File selector, `Browse…` picker, `~/` path expansion, automatic MIME detection via `QMimeDatabase`, and an auto-closing image hover preview showing thumbnail, resolution, and file size.

### 🎨 Themes & Customization
- **Theme Engine:** Fully compatible with your system KDE palette or 60+ built-in [NvChad (base46)](https://github.com/NvChad/base46) themes.
- **Live Theme Picker:** Open it with `Alt+T`. A two-pane dialog: search on the left (the `All / Dark / Light` filter icons sit in the footer; hover them for counts), where every row shows the theme's own "Aa" tile, its name, a dark/light icon and an `Active` badge. A preview pane on the right shows the highlighted theme as a code sample with its accent colours. The whole app previews the theme live as you arrow through the list, and the window behind the dialog is softly blurred. `Enter`, double-click or **Apply theme** keeps it; `Esc` puts the old theme back.
- **Typography:** Stepper and presets for application-wide monospace font size and weight.

---

## Keyboard Shortcuts

sift is designed to be fully driven without touching the mouse. Press <kbd>F1</kbd> inside the app for the full shortcut overlay.

| Shortcut | Action |
| --- | --- |
| <kbd>Ctrl</kbd> + <kbd>Enter</kbd> | Send request |
| <kbd>Ctrl</kbd> + <kbd>L</kbd> | Focus URL bar (paste cURL here to import) |
| <kbd>Ctrl</kbd> + <kbd>B</kbd> | Toggle sidebar |
| <kbd>Ctrl</kbd> + <kbd>H</kbd> | Toggle **History** panel & focus filter |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>B</kbd> | Toggle **Bookmarks** panel & focus filter |
| <kbd>Ctrl</kbd> + <kbd>K</kbd> | Toggle **Cookies** panel & focus filter |
| <kbd>Ctrl</kbd> + <kbd>,</kbd> | Toggle **Settings** panel |
| <kbd>Esc</kbd> | Cancel running request / Close search |
| <kbd>Ctrl</kbd> + <kbd>1</kbd> / <kbd>2</kbd> / <kbd>3</kbd> / <kbd>4</kbd> | Switch to **Preview** / **Params** / **Headers** / **Body** tab |
| <kbd>Alt</kbd> + <kbd>1</kbd> / <kbd>2</kbd> / <kbd>3</kbd> / <kbd>4</kbd> | Switch to **Pretty** / **Raw** / **Headers** / **Render** view |
| <kbd>Ctrl</kbd> + <kbd>F</kbd> | Search in response |
| <kbd>Ctrl</kbd> + <kbd>S</kbd> | Save response to disk (raw or formatted) |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>C</kbd> | Copy response body |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>C</kbd> | Copy JSON path of current line |
| <kbd>Ctrl</kbd> + <kbd>D</kbd> | Bookmark current tab |
| <kbd>Ctrl</kbd> + <kbd>Ctrl</kbd> / <kbd>Alt</kbd> + <kbd>Alt</kbd> | Zoom Request / Response pane (toggle) |
| <kbd>Alt</kbd> + <kbd>Z</kbd> | Toggle line wrapping |
| <kbd>Ctrl</kbd> + <kbd>\</kbd> | Toggle Side-by-Side / Stacked layout |
| <kbd>Alt</kbd> + <kbd>T</kbd> | Open Theme Picker |
| <kbd>Ctrl</kbd> + <kbd>T</kbd> / <kbd>Ctrl</kbd> + <kbd>W</kbd> | New tab / Close tab |
| <kbd>Shift</kbd> + <kbd>Arrows</kbd> | Select text in Pretty / Raw / Headers |
| <kbd>Home</kbd> / <kbd>End</kbd> | Go to start / end of line (`Fn+Left` / `Fn+Right`) |
| <kbd>Ctrl</kbd> + <kbd>Home</kbd> / <kbd>End</kbd> | Jump to top / bottom of document |

---

## Building from Source

### Prerequisites

- C++20 compatible compiler (GCC 11+ or Clang 13+)
- CMake 3.21+
- Qt 6 (Widgets, Network)
- zlib

#### Debian / Ubuntu / Linux Mint
```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev zlib1g-dev
```

#### Fedora / RHEL
```bash
sudo dnf install gcc-c++ cmake qt6-qtbase-devel zlib-devel
```

#### Arch Linux / Manjaro
```bash
sudo pacman -S base-devel cmake qt6-base zlib
```

### Build & Run

```bash
git clone https://github.com/xlr8abhi/sift.git
cd sift
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)

# Launch sift
./build/sift
```

### Install Desktop Launcher (Optional)

To integrate `sift` into your application launcher and system menu:

```bash
# Per-user installation
mkdir -p ~/.local/bin ~/.local/share/applications ~/.local/share/icons/hicolor/scalable/apps
cp build/sift ~/.local/bin/
cp data/sift.svg ~/.local/share/icons/hicolor/scalable/apps/sift.svg
sed "s|Exec=.*|Exec=$HOME/.local/bin/sift|" data/sift.desktop > ~/.local/share/applications/sift.desktop

# Refresh desktop database & icon cache
update-desktop-database ~/.local/share/applications
gtk-update-icon-cache -f -t ~/.local/share/icons/hicolor 2>/dev/null || true
```

*(Built primarily for Linux/KDE, `sift` also compiles natively on **macOS** (`brew install qt cmake`) and **FreeBSD** (`pkg install cmake qt6-base`).)*

---

## Where Your Data Lives

Everything is stored locally as plain, inspectable files — no database locks or cloud sync:

| Data | Location |
| --- | --- |
| Settings (`sift.ini`) | `~/.config/sift/sift.ini` |
| History (one JSON per request) | `~/.local/share/sift/history/` |
| Bookmarks | `~/.local/share/sift/bookmarks.json` |
| Cookies | `~/.local/share/sift/cookies.json` |
| Open tabs session | `~/.local/share/sift/session.json` |
| Custom NvChad (`.lua`) themes | `~/.config/sift/themes/` |

---

## Project Structure

```
sift/
├── CMakeLists.txt        # CMake build configuration
├── ABOUT.md              # Purpose, workflow, and design philosophy
├── DEVELOPING.md         # In-depth technical guide & architecture notes
├── data/
│   ├── sift.desktop      # Desktop entry launcher
│   └── sift.svg          # Application icon
└── src/
    ├── main.cpp          # App entry point & initialization
    ├── MainWindow.*      # Main application window, panels & settings
    ├── RequestTab.*      # Request editor, networking & response views
    ├── KeyValueTable.*     # Params / Headers / Form key-value table
    ├── MultipartTable.*    # Multipart/form-data editor with file upload & image preview
    ├── FoldingEdit.*     # Virtualized code viewer with folds & line numbers
    ├── ResponseWidgets.* # Kinetic smooth scrolling, status-bar path & buttons
    ├── JsonFormat.*      # Key-order preserving JSON formatter
    ├── HtmlFormat.*      # Background HTML/XML re-indenter
    ├── CurlParser.*        # cURL import parser
    ├── HistoryStore.*      # Local disk history persistence
    ├── CookieJar.*         # Shared persistent cookie jar & Netscape import
    ├── CookieList.*        # Collapsible domain-grouped Cookies panel tree
    ├── CookieDialog.*      # Add/edit/delete cookie dialog
    ├── SaveResponseDialog.* # Save response to disk dialog
    └── Theme.*             # KDE & base46 theme engine
```

---

## Contributing

Contributions, bug reports, and ideas are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md), [ABOUT.md](ABOUT.md), and [DEVELOPING.md](DEVELOPING.md) before opening a PR.

---

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.
