<div align="center">

<img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/store-art/app-tile-300x300.png" alt="MyOpenSpace logo" width="140" height="140">

# MyOpenSpace

**Documents, spreadsheets and presentations in one fast, native, open-source desktop app.**

Built with C++17 and Qt 6 Widgets. No Electron. No web views. No telemetry.

[![Release](https://img.shields.io/github/v/release/arshc0der/MyOpenSpace?include_prereleases&label=release)](https://github.com/arshc0der/MyOpenSpace/releases)
[![CI](https://github.com/arshc0der/MyOpenSpace/actions/workflows/ci.yml/badge.svg)](https://github.com/arshc0der/MyOpenSpace/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![Qt](https://img.shields.io/badge/Qt-6.5%2B-41cd52)
![Platforms](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey)
[![PRs welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)
[![Code of Conduct](https://img.shields.io/badge/code%20of%20conduct-Contributor%20Covenant-ff69b4.svg)](CODE_OF_CONDUCT.md)

[![Stars](https://img.shields.io/github/stars/arshc0der/MyOpenSpace?style=flat-square&color=eab308)](https://github.com/arshc0der/MyOpenSpace/stargazers)
[![Forks](https://img.shields.io/github/forks/arshc0der/MyOpenSpace?style=flat-square)](https://github.com/arshc0der/MyOpenSpace/network/members)
[![Issues](https://img.shields.io/github/issues/arshc0der/MyOpenSpace?style=flat-square)](https://github.com/arshc0der/MyOpenSpace/issues)
[![Downloads](https://img.shields.io/github/downloads/arshc0der/MyOpenSpace/total?style=flat-square&color=0ea5e9)](https://github.com/arshc0der/MyOpenSpace/releases)
[![Last commit](https://img.shields.io/github/last-commit/arshc0der/MyOpenSpace?style=flat-square)](https://github.com/arshc0der/MyOpenSpace/commits/main)

<a href="https://get.microsoft.com/installer/download/9pbq5cklx0xs?referrer=appbadge" target="_self">
  <img src="https://get.microsoft.com/images/en-us%20dark.svg" width="200" alt="Get MyOpenSpace from Microsoft Store" />
</a>

<sub>Stable download: always the latest store version, with automatic updates.</sub>

[**Download**](https://github.com/arshc0der/MyOpenSpace/releases/latest) ·
[Documentation](docs/README.md) ·
[Build from source](docs/BUILDING.md) ·
[Contribute](CONTRIBUTING.md) ·
[Roadmap](docs/ROADMAP.md) ·
[Report a bug](https://github.com/arshc0der/MyOpenSpace/issues/new/choose)

</div>

<p align="center">
  <img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/screenshots/01-home.png" alt="MyOpenSpace launcher" width="900">
</p>

---

## Table of contents

- [Why MyOpenSpace](#why-myopenspace)
- [What is new in 0.8.0](#what-is-new-in-080)
- [The three apps](#the-three-apps)
- [Screenshots](#screenshots)
- [Install](#install)
- [Build from source](#build-from-source)
- [Using MyOpenSpace](#using-myopenspace)
- [Features](#features)
- [Supported file formats](#supported-file-formats)
- [Project layout](#project-layout)
- [Documentation](#documentation)
- [Status and limitations](#status-and-limitations)
- [Contributing](#contributing)
- [Community and support](#community-and-support)
- [Security](#security)
- [Citing MyOpenSpace](#citing-myopenspace)
- [Star history](#star-history)
- [Author](#author)
- [License](#license)

## Why MyOpenSpace

- **Native.** Every control (title bar, ribbon, tabs, dialogs) is a custom-painted Qt widget, and all icons are SVG. There is no browser engine inside.
- **Three apps, one window.** Word processor, spreadsheet and presentation editor share one launcher, one set of tabs and one theme.
- **Safe by default.** Files open in *view mode* first, saves are atomic, and untrusted input is validated before it is parsed.
- **Small and readable.** About 12,000 lines of code, organised as shared services plus one module per app, with documentation for every layer. A new contributor can find their way around in an afternoon.
- **Yours to change.** MIT licensed. Fork it, learn from it, ship it.

## What is new in 0.8.0

- **Office-style look** across all three apps: light title bar, rounded ribbon card, quick-access Save, Undo and Redo, and a Saved / Edited state in the title bar.
- **Editing / Viewing** switch and **Share** menu (copy path, show in folder, email, save a copy).
- **MyWord:** searchable font picker, styles gallery, table of contents, headers and footers, endnotes, columns, picture tools, citations and bibliography, navigation pane.
- **MyExcel:** conditional formatting, cell styles, merge and centre, wrap text, format as table.
- **MyPowerPoint:** font picker, shape shadow, replace across slides, in-place text editing.

The complete list is in [CHANGELOG.md](CHANGELOG.md).

## The three apps

| App | Colour | Purpose | Native formats |
|---|---|---|---|
| **MyWord** | blue | Word processing | DOCX, HTML, Markdown, TXT · export PDF, ODT |
| **MyExcel** | green | Spreadsheets with a formula engine and charts | XLSX, CSV · export PDF |
| **MyPowerPoint** | orange | Presentations with animations and slide show | PPTX · export PDF, PNG |

## Screenshots

<div align="center">

**Launcher**

<img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/screenshots/01-home.png" alt="MyOpenSpace launcher" width="92%">

<br><br>

**MyWord** - ribbon, ruler and page view

<img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/screenshots/02-myword.png" alt="MyWord" width="92%">

<br><br>

**MyExcel** - formulas and charts

<img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/screenshots/03-myexcel.png" alt="MyExcel" width="92%">

<br><br>

**MyPowerPoint** - slides and animations

<img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/screenshots/04-mypowerpoint.png" alt="MyPowerPoint" width="92%">

<br><br>

**Dark theme** - one switch, every app

<img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/screenshots/05-dark-theme.png" alt="Dark theme" width="92%">

<br><br>

**Open source** - MIT licensed, built in the open

<img src="https://raw.githubusercontent.com/arshc0der/MyOpenSpace/refs/heads/main/store-assets/screenshots/06-open-source.png" alt="Open source" width="92%">

</div>

## Install

### Windows

**Recommended:** install from the [Microsoft Store](https://get.microsoft.com/installer/download/9pbq5cklx0xs?referrer=appbadge) for a stable build with automatic updates.

**Or download directly:**

1. Open the [latest release](https://github.com/arshc0der/MyOpenSpace/releases/latest).
2. Download **`MYOPENSPACE_WIN_<version>.exe`** and run it.
3. Prefer no installer? Download the portable **`.zip`**, extract it and run `MyOpenSpace.exe`.

The installer can add Start Menu and desktop shortcuts, and give DOCX, XLSX, PPTX, CSV and HTML files the MyOpenSpace icons. Everything is removed again when you uninstall.

> Windows may show a SmartScreen warning because the installer is not code-signed yet. Choose **More info → Run anyway**, or build from source below.

### Linux

Pre-built Linux packages are on the [roadmap](docs/ROADMAP.md). For now, [build from source](#build-from-source); it takes about two minutes.

## Build from source

```bash
git clone https://github.com/arshc0der/MyOpenSpace.git
cd MyOpenSpace
qmake MyOpenSpace.pro CONFIG+=release
make -j"$(nproc)"          # nmake or jom on Windows (MSVC)
./MyOpenSpace [file ...]      # optional: open files from the command line
```

**Requirements:** Qt **6.5 or newer** with the modules *Core, Gui, Widgets, Concurrent, Svg* **and the Qt private headers**, plus a C++17 compiler.

```bash
# Debian / Ubuntu
sudo apt install build-essential qt6-base-dev qt6-base-private-dev qt6-svg-dev libgl1-mesa-dev
```

Step-by-step guides for Windows, Linux and Qt Creator, plus common errors, are in [docs/BUILDING.md](docs/BUILDING.md).

## Using MyOpenSpace

1. **Launcher.** Pick *MyWord*, *MyExcel* or *MyPowerPoint* to start a new file, use **Open file…**, or click a recent file.
2. **View mode first.** Files open read-only. Press **Enable editing** in the banner (or `Save`) to edit. The switch on the launcher (and in *Settings*) turns this off.
3. **Tabs.** `+` opens a new document, `Ctrl+W` closes a tab, `Ctrl+O` opens files and routes them to the right app.
4. **Themes.** `Ctrl+Shift+D` toggles light and dark; *Settings* offers *Follow system*.
5. **Help.** `F1` opens *About*. All shortcuts are listed in [docs/SHORTCUTS.md](docs/SHORTCUTS.md).


### Quick shortcuts

| Shortcut | Action |
|---|---|
| `Ctrl+N` / `Ctrl+O` / `Ctrl+S` | New / open / save |
| `Ctrl+W` | Close tab |
| `Ctrl+Shift+D` | Toggle light and dark theme |
| `Alt+Q` | "Tell me what you want to do" command search |
| `F11` (MyWord) | Focus mode |
| `F5` (MyPowerPoint) | Start slide show |
| `F1` | About |

## Features

<details>
<summary><b>Shared by all apps</b></summary>

- Microsoft-style **ribbon** with grouped commands, split buttons and colour menus
- **Browser-style tabs**: drag to reorder, middle-click to close, dot for unsaved changes
- Office-style **launcher** with a navigation rail, blank-file tiles and a *Recent* list with *Date modified*
- A **colour theme per app**, plus light, dark and follow-system modes
- **View mode** for every file, including drag-and-drop and command-line opens
- **130+ SVG icons** tinted at runtime to match the theme
- *About*, *Settings* and keyboard-shortcut dialogs
- Atomic saves, unsaved-change prompts and input validation (size limits, ZIP signature checks)
</details>

<details>
<summary><b>MyWord</b></summary>

Rich text (font, size, bold, italic, underline, strike, colour, highlight) · alignment, lists, indentation, line and paragraph spacing · styles (Normal, Title, Heading 1–3, Quote) · tables with row/column insert and delete and cell merge · pictures · hyperlinks · page breaks · find and replace with live highlighting · page setup (size, orientation, margins) · ruler · **document statistics** (reading time, Flesch readability, most used words) · zoom 25 % to 400 % · word count · autosave with crash recovery · multi-tab.
</details>

<details>
<summary><b>MyExcel</b></summary>

**Charts** (column, line, area, pie, donut) with hover tooltips, live updates and PNG export · **selection statistics** in the status bar and a *Statistics* dialog (mean, median, standard deviation, histogram) · 1,048,576 × 16,384 sparse grid · formula bar and name box · multiple sheets · formulas with ranges, operators, automatic recalculation and cycle detection · undo and redo · copy, cut and paste with relative-reference shifting · fill down and right · AutoSum · sort · insert and delete rows and columns (formulas are rewritten) · number, percent, currency, date and text formats · find and replace · zoom · gridline toggle.

Functions: `SUM AVERAGE MIN MAX COUNT COUNTA IF AND OR NOT ROUND ABS SQRT POWER MOD INT CONCAT CONCATENATE LEFT RIGHT LEN UPPER LOWER TRIM TODAY NOW`
</details>

<details>
<summary><b>MyPowerPoint</b></summary>

Slide thumbnails (drag to reorder) · canvas with select, move, resize handles and arrow-key nudge · text boxes, rectangles, rounded rectangles, ellipses, lines and pictures · font, colour, alignment · fill, outline, line weight · arrange (front and back) and align to slide · speaker notes · slide themes and backgrounds · 7 slide transitions · 9 object animations with *On click / With previous / After previous* triggers and an animation pane · full-screen slide show (`F5`, `Shift+F5`) · undo and redo · PPTX import and export · PDF and PNG export.
</details>

## Supported file formats

| Format | Open | Save | Notes |
|---|:---:|:---:|---|
| DOCX | Yes | Yes | MyWord; pictures, headers and footers are saved |
| HTML / HTM | Yes | Yes | MyWord |
| Markdown, TXT | Yes | Yes | MyWord |
| ODT | - | Yes | export only |
| XLSX | Yes | Yes | values, formulas, fonts, fills, number formats; charts are not saved yet |
| CSV | Yes | Yes | MyExcel |
| PPTX | Yes | Yes | unsupported elements are skipped on import |
| PDF | - | Yes | export from all three apps |
| PNG | - | Yes | slide and chart export |

Details and edge cases: [docs/FILE_FORMATS.md](docs/FILE_FORMATS.md).

## Project layout

```
MyOpenSpace/
├── MyOpenSpace.pro        root qmake project (includes the .pri of each module)
├── main.cpp            application entry point
├── core/               services without UI: navigation, files, autosave, theme, icons, async I/O
├── ui/                 shared UI framework: title bar, ribbon, tabs, launcher, dialogs, widgets
├── myword/             MyWord        document/  editor/  importexport/
├── myexcel/            MyExcel       formula/  spreadsheet/  importexport/
├── myppt/              MyPowerPoint  document/  editor/  importexport/
├── resources/          resources.qrc + SVG icons
├── installer/          Windows installer (NSIS) script and artwork
├── store-assets/       Store graphics, logo and screenshots used by this README
├── docs/               documentation
└── .github/            issue and PR templates, CI and release workflows
```

## Documentation

| Start here | |
|---|---|
| [docs/README.md](docs/README.md) | Documentation index |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | How the pieces fit together (15-minute read) |
| [docs/BUILDING.md](docs/BUILDING.md) | Build on Windows, Linux and Qt Creator |
| [docs/ADDING_FEATURES.md](docs/ADDING_FEATURES.md) | Cookbook: add a ribbon command, icon, formula, transition, setting or a whole new app |
| [docs/SHORTCUTS.md](docs/SHORTCUTS.md) | Every keyboard shortcut |
| [docs/FAQ.md](docs/FAQ.md) | Common questions |
| [docs/TESTING.md](docs/TESTING.md) | How to write and run tests |
| [docs/INSTALLER.md](docs/INSTALLER.md) | How the Windows installer works and how to customise it |
| [docs/RELEASING.md](docs/RELEASING.md) | How to cut a release |
| [docs/ROADMAP.md](docs/ROADMAP.md) | Known limitations and planned work |
| [CHANGELOG.md](CHANGELOG.md) | What changed in each version |

Internals per area: [CORE](docs/CORE.md) · [UI framework](docs/UI_FRAMEWORK.md) · [MyWord](docs/MYWORD.md) · [MyExcel](docs/MYEXCEL.md) · [MyPowerPoint](docs/MYPOWERPOINT.md) · [File formats](docs/FILE_FORMATS.md) · [Troubleshooting](docs/TROUBLESHOOTING.md)

## Status and limitations

MyOpenSpace is under active development (current version **0.8.0**). The main gaps today:

- **MyWord:** no spell-check or RTF. On-screen page breaks can differ slightly from the PDF export, which paginates exactly.
- **MyExcel:** no filters, conditional formatting, merged cells or cross-sheet formulas. Charts are not saved into XLSX yet.
- **MyPowerPoint:** no tables, charts, grouping, presenter view or video.
- **Platforms:** Windows and Linux. macOS is not supported yet.

The full list is in [docs/ROADMAP.md](docs/ROADMAP.md). Many items there are marked *good first issue*.

## Contributing

MyOpenSpace is built in the open and **every contribution matters**: code, bug reports, documentation, translations, icons, tests and ideas.

1. Read [CONTRIBUTING.md](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md).
2. Pick something from the [roadmap](docs/ROADMAP.md) or the [issues](https://github.com/arshc0der/MyOpenSpace/issues), or open one to discuss your idea first.
3. Follow the recipes in [docs/ADDING_FEATURES.md](docs/ADDING_FEATURES.md).
4. Open a pull request using the template.

Not sure where to start? Add a spreadsheet function (`SUMIF`, `COUNTIF`, `MEDIAN`), write the first unit tests, or improve a doc page. All three are small and well explained.

Everyone who contributes appears on the [contributors graph](https://github.com/arshc0der/MyOpenSpace/graphs/contributors). Thank you!

## Community and support

- **Questions and ideas:** [GitHub Discussions](https://github.com/arshc0der/MyOpenSpace/discussions)
- **Bugs:** [open an issue](https://github.com/arshc0der/MyOpenSpace/issues/new/choose)
- **How decisions are made:** [GOVERNANCE.md](GOVERNANCE.md)
- **More ways to get help:** [SUPPORT.md](SUPPORT.md)

## Security

Office files are an attack surface. Please report vulnerabilities privately, following [SECURITY.md](SECURITY.md), and not in a public issue.

## Citing MyOpenSpace

If MyOpenSpace helps your work, please cite it. GitHub's **Cite this repository** button uses [CITATION.cff](CITATION.cff). BibTeX:

```bibtex
@software{MyOpenSpace,
  author  = {Arsh},
  title   = {MyOpenSpace: a native open-source office suite built with C++ and Qt},
  year    = {2026},
  version = {0.8.0},
  url     = {https://github.com/arshc0der/MyOpenSpace}
}
```

## Author

Created and maintained by **Arsh** ([@arshc0der](https://github.com/arshc0der)).

## License

MyOpenSpace is released under the [MIT License](LICENSE). It uses the Qt framework under the LGPL v3; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Star history

<a href="https://star-history.com/#arshc0der/MyOpenSpace&Date">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/svg?repos=arshc0der/MyOpenSpace&type=Date&theme=dark" />
    <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/svg?repos=arshc0der/MyOpenSpace&type=Date" />
    <img alt="Star history chart" src="https://api.star-history.com/svg?repos=arshc0der/MyOpenSpace&type=Date" width="85%" />
  </picture>
</a>

## Contributors

<a href="https://github.com/arshc0der/MyOpenSpace/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=arshc0der/MyOpenSpace" alt="Contributors" />
</a>

<div align="center">

If you like MyOpenSpace, a star on the repository helps other people find it.

[![Star on GitHub](https://img.shields.io/github/stars/arshc0der/MyOpenSpace?style=social)](https://github.com/arshc0der/MyOpenSpace)

</div>
