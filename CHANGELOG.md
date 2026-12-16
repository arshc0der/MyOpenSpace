# Changelog

All notable changes to **MyOpenSpace** are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/) (while the major version is `0`, minor releases may contain breaking changes).

Repository: <https://github.com/arshc0der/MyOpenSpace>

## [Unreleased]

### Planned
- Save charts, merged cells and conditional-format rules in XLSX.
- Headers, footers and page numbers in MyWord; images in DOCX.
- Presenter view and tables in MyPowerPoint.
- Automated tests (QtTest) and continuous integration.

See [docs/ROADMAP.md](docs/ROADMAP.md) for the full list.

---

## [0.8.0]

### Added
- **Office-style look** for MyWord, MyExcel and MyPowerPoint: a light, neutral title bar, a rounded ribbon card, and quick-access *Save*, *Undo* and *Redo* buttons with the document name and its *Saved / Edited* state in the title bar.
- **Editing mode** and **Share** buttons next to the ribbon tabs in all three apps. *Editing / Viewing* switches the read-only mode; *Share* can copy the file path, show the file in its folder, start an email, or save a copy.
- **MyWord**
  - Searchable **font picker** with live filtering and a themed scroll bar.
  - **Styles gallery** with live previews (Normal, Title, Heading 1–3, Quote).
  - **Show/Hide ¶** to display paragraph marks, spaces and tabs.
  - **Table of Contents** built from Heading 1–3 paragraphs, with page numbers (*Insert → Contents*).
  - **Sort** selected paragraphs A to Z or Z to A.
  - **Columns** (*Layout → Columns*): two or three text columns; select text first and it is shared evenly between the columns. They are built as a borderless table, so the text does not flow from one column to the next on its own.
  - **Header and Footer** text on every page, with `{page}` and `{pages}` placeholders. Shown on screen, in PDF export and saved to and read from DOCX.
  - **Endnotes** (*Insert → Notes*): a numbered marker in the text and the note collected under *Endnotes* at the end.
  - **Special indent** (first line and hanging) and **text direction** (left to right / right to left) in *Layout → Paragraph*.
  - More text formatting: **Increase / Decrease font size** (Ctrl+] and Ctrl+[), **underline styles** (dashed, dotted, dash-dot, wavy), **character spacing**, **Small Caps**, and **bullet and numbering styles** (circle, square, a. b. c., A. B. C., i. ii. iii., I. II. III.).
  - **Clean up text**: remove extra spaces, trailing spaces and empty paragraphs, or join lines into one paragraph.
  - **Convert text to table** and **table to text**, and **Sample text** (placeholder paragraphs) in the *Insert* tab.
  - **New tabs: Design, References, Mailings, Developer and Copilot**, and new groups on File, Home, Insert, Layout, Review and View, covering the Microsoft Word feature list. Features that are not built yet are real ribbon buttons that open a *Under development* dialog explaining what they will do.
  - **Picture tab** (click a picture first): crop (edges or 1:1, 4:3, 3:2, 16:9, 3:4), resize, rotate and flip, brightness and contrast, saturation, sharpen, grayscale, sepia, black and white, invert, recolor, blur, pixelate, emboss, pencil sketch, remove background, rounded corners and oval, soft shadow, border, transparency, compress, alignment and alt text. Pictures are now saved in and read from .docx files.
  - **Now working (was "under development"):** comments, quick parts and AutoText, shapes, icons, WordArt, charts, screenshots and screen clipping, drop cap (large first letter), text outline, sources, citations and bibliography (APA, MLA, Chicago, Harvard), table of figures, index, line numbers, gridlines, the Editor and accessibility checks, compare documents, print and print preview (through a PDF), and a basic mail merge from a CSV list.
  - **Working now:** Cover page, Blank page, Text box, Signature line, Bookmarks, Captions, Update table of contents, Watermark, Page borders, Page color, Document fonts and paragraph spacing presets, Select all, Scientific notation, Math / Greek / Fractions / Emoji symbols, One page and Multiple pages zoom, Document properties, Save a copy, Translate (opens Google Translate) and Mark as final.
  - The ribbon scrolls sideways (mouse wheel or edge arrows) when a tab is wider than the window.
  - **Navigation** (*View → Headings*): a list of your headings; click one to jump to it.
  - Pages now show as separate sheets with a gap between them, and *Ctrl+Enter* inserts a page break.
- **MyExcel**
  - *Home → Styles* with **Conditional formatting** and **Cell styles** (Good, Bad, Neutral, Heading, Total…).
  - *Home → Cells* with insert/delete rows and columns, and *Merge & Center* in *Alignment*.
  - **Wrap text** per cell (saved to and read from XLSX) and **Format as table** with four colour schemes.
- **MyPowerPoint**
  - **Font picker** for text in shapes, saved to and read from PPTX.
  - *Home → Editing* with **Replace…** across every slide.
  - **Shape shadow** for filled shapes (saved to and read from PPTX).
  - Text is edited **in place** on the slide with a single click.

### Changed
- New application logo and installer artwork; the project is now called MyOpenSpace.

---

## [0.7.0]

### Added
- **MyWord**
  - **Custom margins…** dialog (top, bottom, left, right in cm) in *Layout → Margins*, with validation so at least 3 cm of text area remains.
  - Custom right-click menu: clipboard, formatting toggles, links, table tools, insert submenu, web search for the selection, find and replace, select all.
  - Writing aids not found in Microsoft Word: **typewriter mode** (caret line stays centred), **focus mode** (`F11` hides tabs, ribbon and status bar), **word goal** with live progress and reading time in the status bar, and **copy as Markdown**.
  - Paragraph shading and table-cell shading (multi-cell selections supported) in *Layout → Shading*.
  - Symbol picker (28 common symbols) in *Insert → Text*.
- **MyExcel** — custom right-click menu for cells (clipboard, insert/delete, sort, merge, AutoFit, create chart, statistics, find and replace).
- **MyPowerPoint** — custom right-click menus for slide objects (clipboard, duplicate, delete, arrange, align) and for slide thumbnails (new, duplicate, delete, move, start show).
- **All apps** — modern, rounded, theme-aware drop-down and context menus (`MenuStyle`).

### Fixed
- **MyWord:** page margins now apply correctly on all four sides. Margins are applied as viewport margins on the editor, and the document's built-in 4 px margin is set to 0 (in the editor and in PDF export), so the editor, ruler and exported PDF agree.

---

## [0.6.0]

### Added
- **All apps** — "Tell me what you want to do…" command search in the ribbon corner (`Alt+Q`) that finds and runs any ribbon command.
- **MyWord** — superscript, subscript, change case (UPPERCASE / lowercase / Capitalize), Format Painter, paste as plain text, insert date/time and horizontal line.
- **MyExcel**
  - New functions: `COUNTIF`, `SUMIF`, `AVERAGEIF`, `VLOOKUP`, `MEDIAN`, `STDEV`, `PRODUCT`, `IFERROR`, `ISNUMBER`, `ROUNDUP`, `ROUNDDOWN`, `PI` (with a new *Lookup* category in the Formulas tab).
  - New **Format** tab: conditional formatting (greater than, less than, equal to, text contains; four colour styles), merge/unmerge cells, AutoFit column width, column width and row height.
- **MyPowerPoint** — triangle, diamond, arrow and star shapes (also in PPTX); slide-show black screen (`B`), white screen (`W`) and laser pointer (`L`).

### Notes
- Merged cells and conditional-format rules are not saved in XLSX yet and are not undoable.

---

## [0.5.0]

### Added
- **MyExcel**
  - **Charts:** column, line, area, pie and donut with the Office colour palette, hover tooltips, live updates and PNG export.
  - **Selection statistics** (average, count, sum) in the status bar and a **Statistics** dialog (mean, median, min, max, range, sample standard deviation, variance, histogram).
- **MyWord** — *Document Statistics*: reading time, Flesch readability score with a plain-language level, sentence count, average word length and the most used words.
- **Launcher** — Office-style start screen: navigation rail (Home, Open, Settings, About), flat "blank document / workbook / presentation" tiles and a *Recent* list with a *Date modified* column.
- `IconButton` checked state.

### Changed
- Title bar and status bar use a flat app colour.
- Chart colours follow the Office default palette; columns are flat.

### Fixed
- Ribbon icons not showing: the icon name is now stored in the action property `iconName` (the built-in `icon` property is a `QIcon` and discarded the string).
- Icon resource path: `resources.qrc` lists `icons/<name>.svg` under prefix `/` and the loader reads `:/icons/<name>.svg` (with a fallback to the older path and a clear warning for a missing icon).

---

## [0.4.0]

### Added
- **MyPowerPoint** — slide thumbnails (drag to reorder), canvas with move / resize / rotate and nudge, text boxes, rectangles, rounded rectangles, ellipses, lines and pictures, speaker notes, slide backgrounds and themes, 7 slide transitions, 9 object animations with click/with-previous/after-previous triggers and an animation pane, full-screen slide show (`F5`, `Shift+F5`), undo/redo, PPTX import/export, PDF and PNG export.
- **About**, **Settings** and **Keyboard shortcuts** dialogs (`F1`); link to the GitHub repository.
- **MyWord** — horizontal ruler with margin shading and a *Ruler* toggle.
- 16 new SVG icons (126 in total).

### Changed
- MyPowerPoint card on the launcher now opens a real workspace; `.pptx` files open from the launcher, drag-and-drop and the command line.

---

## [0.3.0]

### Added
- **MyWord** — rich text editing, tables, pictures, links, find and replace bar, page setup, zoom, word count, DOCX / HTML / Markdown / TXT open and save, PDF / ODT export, autosave with crash recovery.
- **MyExcel** — sparse spreadsheet grid, formula bar and name box, multiple sheets, formula engine (`SUM`, `AVERAGE`, `IF`, `CONCAT`, …) with ranges, recalculation and cycle detection, undo/redo, fill, sort, insert/delete rows and columns, cell formatting, XLSX / CSV open and save, PDF export.
- Microsoft-style ribbon, browser-style document tabs with unsaved-change indicator, per-app colour themes, **open any file in view mode** (with an *Enable editing* banner), toast notifications and unsaved-changes prompts.
- SVG icon set (110 icons).

---

## [0.1.0]

### Added
- Application shell: frameless window with custom title bar, launcher with three app cards, light / dark / system themes, smooth hover animations.
- Core services: application navigation, shared file manager (recent files, validation), autosave manager, theme manager with reduced-motion support.
- qmake build configuration.