# xmdv 1.0.0

xmdv — MD File Viewer for Linux — is a fast, read-only Markdown reader built
with C++17 and GTK4 (gtkmm-4.0). It is the Linux port of WinMDV and keeps its
look, layout, limits and keyboard shortcuts as closely as GTK allows.

## Features

- CommonMark plus the GitHub extensions WinMDV enables in MD4C: tables, task
  lists, strikethrough and permissive autolinks (URL, www and e-mail)
- Headings, emphasis, inline code, fenced and indented code blocks, nested
  block quotes, bullet, numbered and task lists, horizontal rules; raw HTML is
  shown as text
- Inline pictures: local PNG, JPEG, GIF, BMP, WebP, TIFF and ICO files (up to
  32 MB, decoded by gdk-pixbuf) are drawn in the text at their own size scaled
  by the text size, shrunk to fit the reader width or their table column; pictures
  over 2000 pixels are reduced once when decoded. Clicking a picture opens it
  in the default image viewer. Remote URLs and missing files stay
  `[Image: alt]` links
- YAML front matter (`---` at the very top) is shown as a highlighted code
  block instead of a rule and a heading, and is left out of the contents
- Syntax highlighting in fenced code blocks with a language: C/C++, C#,
  Java/Kotlin, JavaScript/TypeScript, JSON, Python, PowerShell, shell, batch,
  Rust, Go, Swift, SQL, YAML, INI/TOML, XML/HTML, CSS, CMake, Lua, Ruby, PHP
  and diff; other code stays plain
- Emoji shortcodes such as `:rocket:` and `:tada:` (the common GitHub set)
  outside code; showing them needs a colour emoji font, e.g. Noto Color Emoji
- Print or save as PDF (Ctrl+P or the Print button) through the GTK print
  dialog; the paper always gets Ayu Light at 100 % with the file name and page
  number at the foot of each page
- Tables with header row, column alignment and grid lines; a table wider than
  the reader scrolls sideways instead of wrapping its cells
- Contents sidebar listing up to 2000 headings as a collapsible tree; clicking
  a heading scrolls to it, the current section follows the reading position,
  and the sidebar can be resized or hidden
- Links: `#slug` anchors scroll inside the document, relative Markdown links
  open in a new tab, `http`, `https` and `mailto` links open in the desktop's
  default application
- Up to 20 documents in tabs, at most two rows of 10; each tab shows the file
  name (ellipsized) with the full path as tooltip, and middle-click closes it.
  Opening more files than fit shows a warning that lists the refused files
- Right-click a tab for its menu: Copy File Name, Copy Full Path (to the
  clipboard; the status line confirms), Show in Folder (the file manager with
  the file selected), Reload and Close
- Automatic reload when an open file changes on disk; a file that failed to
  load (missing, locked, mid-write) is retried until it can be read
- Encodings: UTF-8 with or without BOM, UTF-16 LE/BE with BOM, otherwise
  Windows-1252 (built-in table, no iconv needed); files over 64 MB are refused
- Ayu Dark and Ayu Light themes with the MarkText palettes, switched with the
  toolbar button or Ctrl+T
- Find bar (Ctrl+F, F3 / Shift+F3)
- One text size, 50 % to 250 % in 10 % steps, for body text, headings, code,
  tables and the contents sidebar: drag the slider at the right of the status
  bar, click its small or large "A", or use Ctrl+Plus / Minus, Ctrl+wheel or
  the wheel over the slider; click the percentage or press Ctrl+0 for 100 %.
  The reading position is kept when the size changes
- Open the current file in the desktop's default text editor (Ctrl+E); a
  failed launch is reported in the status bar. The reader shows a caret,
  placed by a click or a find; the editor opens at that line (or at the
  first line shown when the caret is scrolled away), as WinMDV does with
  Notepad. GNOME Text Editor, gedit, xed and pluma get `FILE +LINE:COLUMN`,
  Kate and KWrite `--line --column`, Geany `--line`, VS Code `--goto` and
  Sublime Text `FILE:LINE:COLUMN`, also as Flatpak or Snap. Other editors
  open at the top. GNOME Text Editor keeps a file it already has open at
  its own place
- Clickable chrome reacts to the mouse: toolbar buttons, tabs, tab close
  buttons and the text-size controls light up under the pointer, toolbar
  buttons show a hand cursor, and Edit, Reload and Print are greyed out
  while no file is open
- Help Topics (the Help button or F1): a scrollable page with the reading,
  toolbar, tab menu, text size, shortcut keys and settings guide, in the
  current theme's colours; the About button shows the version
- Drag and drop files onto the window
- Single instance: launching `xmdv file.md` while xmdv runs opens the file in
  the existing window (the 20-tab warning applies there too)
- Open tabs, active tab, reading positions, folded contents entries, window
  size, sidebar width, contents visibility and theme are remembered between
  runs

## Requirements

- A C++17 compiler
- CMake 3.16 or newer
- gtkmm 4.10 or newer (`libgtkmm-4.0-dev`)
- Network access on first configure: CMake fetches MD4C at the commit WinMDV
  pins and verifies its SHA-256

Ubuntu 24.04 is the baseline (the same packages work in WSLg):

```sh
sudo apt update
sudo apt install build-essential cmake libgtkmm-4.0-dev
```

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j && ctest --test-dir build
```

If configure stops at `md4c-populate` ("Build step for md4c failed"), the MD4C
download from codeload.github.com failed (network, proxy or firewall). Retry
with a working connection or proxy (`https_proxy`), or point CMake at a copy of
the pinned commit (`7fc1815a5eeba2af7d6120a76202bf59f3b6e6e4`) that you
downloaded or cloned yourself, which needs no network:

```sh
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_MD4C=/path/to/md4c
```

Run it with a graphical display (including WSLg):

```sh
./build/xmdv [file.md ...]
```

Install it to register the launcher, the `text/markdown` association and the
application icon with the desktop:

```sh
sudo cmake --install build
```

## Command line

```text
xmdv [options] [file ...]
  --profile <dir>   keep settings.ini in <dir> instead of the default
  --smoke-test      load the files, report and exit (used by tests)
  --report <file>   write the smoke-test report to <file>
  --help, -h        show help
  --version         show the version
```

## Keyboard shortcuts

| Keys | Action |
| --- | --- |
| Ctrl+O | Open files |
| Ctrl+W | Close tab |
| Ctrl+Tab / Ctrl+Shift+Tab | Next / previous tab |
| Ctrl+1 … Ctrl+9 | Go to tab 1 … 9 |
| Ctrl+F, F3, Shift+F3 | Find, find next, find previous |
| Ctrl+B | Show or hide the contents |
| Ctrl+E | Edit externally |
| Ctrl+R, F5 | Reload |
| Ctrl+P | Print or save as PDF |
| Ctrl+T | Switch between Ayu Dark and Ayu Light |
| Ctrl+Plus / Ctrl+Minus / Ctrl+0 | Larger / smaller / normal text size |
| Ctrl+wheel | Larger / smaller text size |
| F6 | Move focus between contents and document |
| F1 | Help Topics (Esc closes the help window) |
| Alt+X | Exit |
| Esc | Close the find bar |

## Settings

Settings live in `~/.config/xmdv/settings.ini` (`$XDG_CONFIG_HOME/xmdv` when
that variable is set). The file is created with defaults when it is missing
and is rewritten whenever tabs, the theme, the text size (`TextScale`, in percent), the
window or the sidebar change.

## Limits

- 20 open documents (two rows of 10 tabs)
- 2000 entries in the contents sidebar
- 64 MB per file
- 32 MB per inline picture; pictures over 2000 pixels are reduced

## License

MIT, see [LICENSE](LICENSE). Third-party components and credits are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
