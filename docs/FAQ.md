# Frequently asked questions

## General

**What is MyOpenSpace?**
A free, open-source desktop office suite: MyWord (documents), MyExcel (spreadsheets) and MyPowerPoint (presentations), written in C++17 with Qt 6 Widgets.

**Is it a replacement for Microsoft Office or LibreOffice?**
Not yet. It covers the everyday basics and is growing. Read [ROADMAP.md](ROADMAP.md) for what is missing before you depend on it for important work.

**Which platforms are supported?**
Windows and Linux. macOS is on the [roadmap](ROADMAP.md).

**Is it free? Can I use it at work?**
Yes. MyOpenSpace is under the [MIT License](../LICENSE). It uses Qt under the LGPL; see [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

**Does it send any data anywhere?**
No part of the project is built to do that. MyOpenSpace does not use Qt's network module, and nothing is uploaded. You can check this in the source: the Qt modules used are listed in [MyOpenSpace.pro](../MyOpenSpace.pro).

## Using it

**Why does my file open read-only?**
MyOpenSpace opens files in *view mode* first, so a file is never changed by accident. Click **Enable editing** in the banner. To turn this off, use the switch on the launcher or in *Settings*.

**Which file types can I open?**
DOCX, HTML, Markdown and text in MyWord; XLSX and CSV in MyExcel; PPTX in MyPowerPoint. See [FILE_FORMATS.md](FILE_FORMATS.md).

**Can I open old `.doc`, `.xls` or `.ppt` files?**
Not yet. Save them as DOCX, XLSX or PPTX in another program first.

**Will MyOpenSpace change my default programs?**
No. The installer only adds MyOpenSpace to the *Open with* list and gives those file types the MyOpenSpace icons. Windows decides the default; the installer's last page opens the Default apps settings if you want to choose MyOpenSpace yourself.

**I picked MyOpenSpace as default and then uninstalled it. What happens?**
The uninstaller removes every file-type entry it created. Windows then falls back to another app, or asks you to choose one.

**My document looks different in Microsoft Word.**
MyOpenSpace supports a subset of DOCX. Images, headers and footers are not supported yet. See the table in [FILE_FORMATS.md](FILE_FORMATS.md#docx).

**Is my work saved automatically?**
MyWord has autosave with crash recovery. MyExcel and MyPowerPoint do not yet. Save with `Ctrl+S` often.

**Why do the charts disappear when I save as XLSX?**
Charts are not written to XLSX yet. They are on the [roadmap](ROADMAP.md). You can export a chart as PNG.

## Installing

**Windows shows a SmartScreen warning.**
The installer is not code-signed yet (certificates are expensive for a volunteer project). Choose **More info → Run anyway**, check the SHA-256 in `SHA256SUMS.txt` on the release page, or build from source.

**What is the portable zip?**
The same app without an installer. Extract it anywhere and run `MyOpenSpace.exe`.

**How do I uninstall?**
*Settings → Apps → Installed apps → MyOpenSpace → Uninstall*, or use the *Uninstall* shortcut in the Start Menu.

## Building

**The build says `private/qzipreader_p.h: No such file`.**
Install the Qt private headers (`qt6-base-private-dev` on Debian/Ubuntu). See [BUILDING.md](BUILDING.md#common-build-errors).

**Which Qt version should I use?**
Qt 6.5 or newer. Build and run with the same Qt version, because MyOpenSpace uses Qt's private zip classes.

**The icons are missing.**
Run *Build → Run qmake* and rebuild. See [TROUBLESHOOTING.md](TROUBLESHOOTING.md#icons-are-missing).

## Contributing

**How do I start?**
Read [CONTRIBUTING.md](../CONTRIBUTING.md), pick a *good first issue* from the [roadmap](ROADMAP.md) and follow the recipe in [ADDING_FEATURES.md](ADDING_FEATURES.md).

**Do I need to be an expert?**
No. Documentation fixes, small formulas, icons and tests are all useful, and reviewers will help you.

**Where do I report a security problem?**
Privately, as described in [SECURITY.md](../SECURITY.md).
