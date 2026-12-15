// MyWord: the extra ribbon tabs and groups (Design, References, Mailings, Developer, Copilot ...) and the dialogs of the
// features that already work. Features that are planned but not built yet are real buttons that open the
// "under development" dialog, so the ribbon already shows where they will live.
#include "wordworkspace.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDate>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QTextCursor>
#include <QUrl>
#include <QTextEdit>

#include "myword/document/worddocument.h"
#include "myword/editor/pageview.h"
#include "ui/dialogs/themeddialog.h"
#include "ui/ribbon/colormenu.h"
#include "ui/ribbon/ribbon.h"

namespace {

// A colour swatch button that opens the colour chooser; `target` must outlive the button.
QPushButton *colorButton(QWidget *parent, QColor *target)
{
    auto *b = new QPushButton(parent);
    b->setFixedWidth(100);
    auto refresh = [b, target] {
        b->setText(target->name().toUpper());
        b->setStyleSheet(QStringLiteral("QPushButton{background:%1;color:%2;}").arg(target->name(), target->lightness() > 140 ? QStringLiteral("#000000") : QStringLiteral("#ffffff")));
    };
    refresh();
    QObject::connect(b, &QPushButton::clicked, b, [b, target, refresh] {
        const QColor c = QColorDialog::getColor(*target, b->window(), QObject::tr("Choose a colour"));
        if (c.isValid()) {
            *target = c;
            refresh();
        }
    });
    return b;
}

void touch(WordDocument *d) { d->view()->edit()->document()->setModified(true); }

} // namespace

// ============================================================== helpers for "under development" buttons

QAction *WordWorkspace::soon(const QString &title, const QString &icon, const QString &details, const QKeySequence &shortcut)
{
    QAction *a = makeAction(title, icon, shortcut);
    QString plain = title;
    plain.replace(QLatin1Char('\n'), QLatin1Char(' '));
    a->setToolTip(tr("%1 (under development)").arg(plain));
    connect(a, &QAction::triggered, this, [this, title, details] { FeatureDialog::underDevelopment(window(), title, details); });
    return a;
}

QMenu *WordWorkspace::soonMenu(std::initializer_list<SoonItem> items)
{
    auto *menu = new QMenu(this);
    for (const SoonItem &it : items) menu->addAction(soon(tr(it.title), QLatin1String(it.icon), tr(it.details)));
    return menu;
}

void WordWorkspace::addSoonGroup(RibbonPage *page, const QString &title, std::initializer_list<SoonItem> items, int largeCount)
{
    RibbonGroup *g = page->addGroup(title);
    int i = 0;
    for (const SoonItem &it : items) {
        QAction *a = soon(tr(it.title), QLatin1String(it.icon), tr(it.details));
        if (i < largeCount) {
            g->addLarge(a);
        } else {
            if ((i - largeCount) % 3 == 0) g->beginColumn();
            g->addSmall(a);
        }
        ++i;
    }
}

// ============================================================== File

void WordWorkspace::extendFile(RibbonPage *page)
{
    QAction *props = makeAction(tr("Document\nproperties"), QStringLiteral("info"));
    connect(props, &QAction::triggered, this, [this] { propertiesDialog(); });
    QAction *copy = makeAction(tr("Save a\ncopy"), QStringLiteral("doc-copy"));
    connect(copy, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->exportDialog(QStringLiteral("docx")); });
    RibbonGroup *info = page->addGroup(tr("Info"));
    info->addLarge(props);
    info->addLarge(copy);
    info->beginColumn();
    info->addSmall(soon(tr("Version history"), QStringLiteral("history"), tr("Browse and restore earlier versions of the document.")));
    info->addSmall(soon(tr("Recover unsaved"), QStringLiteral("restore"), tr("Open documents that were not saved before a crash.")));
    info->addSmall(soon(tr("Protect document"), QStringLiteral("lock"), tr("Password, read-only and editing restrictions.")));

    RibbonGroup *print = page->addGroup(tr("Print"));
    print->addLarge(soon(tr("Print"), QStringLiteral("print"), tr("Send the document to a printer."), QKeySequence::Print));
    print->addLarge(soon(tr("Print\npreview"), QStringLiteral("eye"), tr("See every page exactly as it will print.")));

    RibbonGroup *more = page->addGroup(tr("More"));
    more->addLarge(soon(tr("Templates"), QStringLiteral("template"), tr("Start new documents from ready-made templates.")));
    more->addLarge(soon(tr("Account"), QStringLiteral("user"), tr("Sign in and manage your account.")));
    more->addLarge(soon(tr("Word\noptions"), QStringLiteral("settings"), tr("All MyWord settings in one place.")));
    more->beginColumn();
    more->addSmall(soon(tr("Autosave"), QStringLiteral("clock"), tr("Turn automatic saving on or off per document.")));

    auto *formats = soonMenu({ { "Word 97-2003 (.doc)", "file-text", "Save in the old Word format." },
                               { "Macro-enabled (.docm)", "file-text", "Save a document that contains macros." },
                               { "Template (.dotx, .dotm, .dot)", "template", "Save as a reusable template." },
                               { "Rich Text (.rtf)", "file-text", "Save as Rich Text Format." },
                               { "XML document (.xml)", "code", "Save as Word XML." },
                               { "XPS document (.xps)", "file-text", "Save as XPS." } });
    page->addGroup(tr("More formats"))->addLarge(makeAction(tr("More\nformats"), QStringLiteral("file-text")), formats);
}

// ============================================================== Home

void WordWorkspace::extendHome(RibbonPage *page)
{
    auto *selectMenu = new QMenu(this);
    QAction *selectAll = makeAction(tr("Select all"), QStringLiteral("select"), QKeySequence::SelectAll);
    connect(selectAll, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->selectAllText(); });
    selectMenu->addAction(selectAll);
    selectMenu->addAction(soon(tr("Select similar formatting"), QStringLiteral("select"), tr("Select every piece of text that looks like the current one.")));
    selectMenu->addAction(soon(tr("Select objects"), QStringLiteral("select"), tr("Pick pictures and shapes instead of text.")));

    RibbonGroup *more = page->addGroup(tr("More"));
    more->addLarge(makeAction(tr("Select"), QStringLiteral("select")), selectMenu);
    more->beginColumn();
    more->addSmall(soon(tr("Text effects"), QStringLiteral("text-effects"), tr("Outline, shadow, glow and reflection on text.")));
    more->addSmall(soon(tr("Multilevel list"), QStringLiteral("multilevel"), tr("Outline numbering such as 1, 1.1, 1.1.1.")));
    more->addSmall(soon(tr("Borders"), QStringLiteral("borders"), tr("Borders and lines around paragraphs.")));
    more->beginColumn();
    more->addSmall(soon(tr("Dictate"), QStringLiteral("mic"), tr("Type with your voice.")));
}

// ============================================================== Insert

void WordWorkspace::extendInsert(RibbonPage *page)
{
    // Cover page, blank page
    QAction *cover = editAction(tr("Cover\npage"), QStringLiteral("cover-page"));
    connect(cover, &QAction::triggered, this, [this] { coverPageDialog(); });
    QAction *blank = editAction(tr("Blank page"), QStringLiteral("blank-page"));
    connect(blank, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->insertBlankPage(); });
    RibbonGroup *cp = page->addGroup(tr("Cover"));
    cp->addLarge(cover);
    cp->beginColumn();
    cp->addSmall(blank);

    // More illustrations (planned)
    auto *illus = soonMenu({ { "Shapes", "shape-star", "Draw rectangles, arrows, stars and more." },
                             { "Icons", "smile", "Insert icons from a built-in library." },
                             { "3D models", "cube", "Insert and rotate 3D models." },
                             { "SmartArt", "smartart", "Diagrams for lists, processes and hierarchies." },
                             { "Chart", "chart-column", "Insert a chart into the document." },
                             { "Screenshot", "camera", "Insert a picture of any open window." },
                             { "Screen clipping", "crop", "Insert a picture of part of the screen." },
                             { "Online pictures", "globe", "Search for pictures on the web." } });
    page->addGroup(tr("More illustrations"))->addLarge(makeAction(tr("More\nillustrations"), QStringLiteral("shape-star")), illus);

    // Text objects
    QAction *textBox = editAction(tr("Text box"), QStringLiteral("text-box"));
    connect(textBox, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->insertTextBox(); });
    QAction *signature = editAction(tr("Signature line"), QStringLiteral("pen-line"));
    connect(signature, &QAction::triggered, this, [this] { signatureDialog(); });
    RibbonGroup *objects = page->addGroup(tr("Text objects"));
    objects->beginColumn();
    objects->addSmall(textBox);
    objects->addSmall(signature);
    objects->addSmall(soon(tr("Quick parts"), QStringLiteral("blocks"), tr("Reusable pieces of content and fields.")));
    objects->beginColumn();
    objects->addSmall(soon(tr("WordArt"), QStringLiteral("wordart"), tr("Decorative, stylised text.")));
    objects->addSmall(soon(tr("Drop cap"), QStringLiteral("dropcap"), tr("A large first letter at the start of a paragraph.")));
    objects->addSmall(soon(tr("Object"), QStringLiteral("object"), tr("Embed a file or another document.")));

    // Bookmarks, cross-reference, comment
    QAction *bookmark = editAction(tr("Bookmark"), QStringLiteral("bookmark"));
    connect(bookmark, &QAction::triggered, this, [this] { bookmarkDialog(); });
    RibbonGroup *marks = page->addGroup(tr("Navigate"));
    marks->beginColumn();
    marks->addSmall(bookmark);
    marks->addSmall(soon(tr("Cross-reference"), QStringLiteral("link"), tr("Refer to a heading, caption or bookmark and keep it up to date.")));
    marks->addSmall(soon(tr("New comment"), QStringLiteral("comment"), tr("Add a comment next to the selected text.")));

    // More symbols
    auto *symbols = new QMenu(this);
    auto addSymbols = [this, symbols](const QString &title, std::initializer_list<const char *> chars) {
        QMenu *sub = symbols->addMenu(title);
        for (const char *ch : chars) {
            const QString symbol = QString::fromUtf8(ch);
            connect(sub->addAction(symbol), &QAction::triggered, this, [this, symbol] { if (auto *d = wordDoc()) d->insertSymbol(symbol); });
        }
    };
    addSymbols(tr("Math"), { "∑", "∫", "√", "∞", "≈", "≠", "≤", "≥", "±", "×", "÷", "∂", "∆", "π" });
    addSymbols(tr("Greek letters"), { "α", "β", "γ", "δ", "ε", "θ", "λ", "μ", "π", "σ", "φ", "ω", "Σ", "Δ", "Ω" });
    addSymbols(tr("Fractions"), { "½", "⅓", "⅔", "¼", "¾", "⅛", "⅜", "⅝", "⅞" });
    addSymbols(tr("Emoji"), { "😀", "😂", "😍", "👍", "🙏", "🎉", "⭐", "❤", "✔", "✖", "⚠", "✂" });
    symbols->addSeparator();
    QAction *sci = editAction(tr("Scientific notation (× 10ⁿ)"), QStringLiteral("equation"));
    connect(sci, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->insertScientificNotation(); });
    symbols->addAction(sci);
    symbols->addAction(soon(tr("Matrices, integrals and summations"), QStringLiteral("sigma"), tr("Build full equations with the equation editor.")));
    RibbonGroup *sym = page->addGroup(tr("Symbols"));
    sym->addLarge(makeAction(tr("More\nsymbols"), QStringLiteral("sigma")), symbols);
    sym->addLarge(soon(tr("Equation"), QStringLiteral("equation"), tr("Type and edit mathematical equations.")));

    // Table and picture tools (planned)
    auto *tableTools = soonMenu({ { "Draw table", "edit", "Draw a table cell by cell." },
                                  { "Split table", "split-table", "Cut one table into two." },
                                  { "AutoFit", "col-width", "Fit columns to their content or the window." },
                                  { "Distribute rows", "row-height", "Make all rows the same height." },
                                  { "Distribute columns", "col-width", "Make all columns the same width." },
                                  { "Repeat header rows", "header-rows", "Repeat the first row at the top of every page." },
                                  { "Sort table", "sort-az", "Sort the rows of a table." },
                                  { "Table styles", "palette", "Ready-made table designs." },
                                  { "Table borders", "borders", "Choose which borders a table has." },
                                  { "Formula", "function", "Calculate values inside a table." } });
    auto *pictureTools = soonMenu({ { "Crop", "crop", "Cut away the edges of a picture." },
                                    { "Remove background", "wand", "Take the background out of a picture." },
                                    { "Corrections", "sun", "Brightness and contrast." },
                                    { "Color", "palette", "Recolour a picture." },
                                    { "Artistic effects", "wand", "Sketch, paint and other effects." },
                                    { "Picture styles", "frame", "Frames, shadows and shapes." },
                                    { "Picture border", "frame", "Add a border around a picture." },
                                    { "Picture effects", "shadow", "Shadow, glow and reflection." },
                                    { "Transparency", "droplet", "Make part of a picture see-through." },
                                    { "Compress pictures", "compress", "Make the file smaller." },
                                    { "Alt text", "accessibility", "Describe a picture for screen readers." } });
    RibbonGroup *tools = page->addGroup(tr("More tools"));
    tools->addLarge(makeAction(tr("Table\nextras"), QStringLiteral("table")), tableTools);
    tools->addLarge(makeAction(tr("Picture\ntools"), QStringLiteral("image")), pictureTools);
}

// ============================================================== Design

void WordWorkspace::buildDesign()
{
    RibbonPage *page = m_ribbon->addPage(tr("Design"));

    RibbonGroup *fmt = page->addGroup(tr("Document formatting"));
    fmt->addLarge(soon(tr("Themes"), QStringLiteral("palette"), tr("Colours, fonts and effects that go together.")));
    auto *fontMenu = new QMenu(this);
    for (const char *family : { "Calibri", "Arial", "Georgia", "Times New Roman", "Cambria", "Segoe UI", "Verdana", "Courier New", "Trebuchet MS", "Tahoma" }) {
        const QString f = QString::fromLatin1(family);
        connect(fontMenu->addAction(f), &QAction::triggered, this, [this, f] { if (auto *d = wordDoc()) d->setDocumentFont(f); });
    }
    fmt->addLarge(makeAction(tr("Fonts"), QStringLiteral("fonts")), fontMenu);
    auto *spacing = new QMenu(this);
    const struct { const char *t; int preset; } presets[] = { { "Default", 0 }, { "Compact", 1 }, { "Relaxed", 2 }, { "Open", 3 } };
    for (const auto &p : presets)
        connect(spacing->addAction(tr(p.t)), &QAction::triggered, this, [this, preset = p.preset] { if (auto *d = wordDoc()) d->applySpacingPreset(preset); });
    fmt->addLarge(makeAction(tr("Paragraph\nspacing"), QStringLiteral("line-spacing")), spacing);
    fmt->beginColumn();
    fmt->addSmall(soon(tr("Colors"), QStringLiteral("palette"), tr("Change the colour scheme of the whole document.")));
    fmt->addSmall(soon(tr("Effects"), QStringLiteral("shadow"), tr("Change how shapes and lines look.")));
    fmt->addSmall(soon(tr("Set as default"), QStringLiteral("check"), tr("Use the current design for every new document.")));

    QAction *watermark = editAction(tr("Watermark"), QStringLiteral("watermark"));
    connect(watermark, &QAction::triggered, this, [this] { watermarkDialog(); });
    auto *pageColor = new ColorMenu(tr("No colour"), this);
    connect(pageColor, &ColorMenu::colorPicked, this, [this](const QColor &c) {
        if (auto *d = wordDoc()) { PageSetup ps = d->pageSetup(); ps.pageColor = c; d->setPageSetup(ps); touch(d); }
    });
    connect(pageColor, &ColorMenu::noColorPicked, this, [this] {
        if (auto *d = wordDoc()) { PageSetup ps = d->pageSetup(); ps.pageColor = QColor(Qt::white); d->setPageSetup(ps); touch(d); }
    });
    QAction *borders = editAction(tr("Page\nborders"), QStringLiteral("page-border"));
    connect(borders, &QAction::triggered, this, [this] { pageBorderDialog(); });
    RibbonGroup *bg = page->addGroup(tr("Page background"));
    bg->addLarge(watermark);
    bg->addLarge(makeAction(tr("Page\ncolor"), QStringLiteral("background")), pageColor);
    bg->addLarge(borders);
}

// ============================================================== Layout

void WordWorkspace::extendLayout(RibbonPage *page)
{
    auto *breaks = new QMenu(this);
    QAction *pageBreak = editAction(tr("Page break"), QStringLiteral("page-break"));
    connect(pageBreak, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->insertPageBreak(); });
    breaks->addAction(pageBreak);
    breaks->addAction(soon(tr("Column break"), QStringLiteral("page-break"), tr("Move the text after the cursor to the next column.")));
    breaks->addAction(soon(tr("Section break (next page)"), QStringLiteral("page-break"), tr("Start a new section with its own page layout on a new page.")));
    breaks->addAction(soon(tr("Section break (continuous)"), QStringLiteral("page-break"), tr("Start a new section on the same page.")));
    RibbonGroup *g = page->addGroup(tr("Breaks"));
    g->addLarge(makeAction(tr("Breaks"), QStringLiteral("page-break")), breaks);
    g->beginColumn();
    g->addSmall(soon(tr("Line numbers"), QStringLiteral("line-numbers"), tr("Number the lines of text in the margin.")));
    g->addSmall(soon(tr("Hyphenation"), QStringLiteral("hyphen"), tr("Break long words at the end of a line.")));

    auto *arrange = soonMenu({ { "Position", "position", "Place a picture or shape on the page." },
                               { "Wrap text", "wrap", "Choose how text flows around a picture." },
                               { "Bring forward", "bring-front", "Move an object in front of others." },
                               { "Send backward", "send-back", "Move an object behind others." },
                               { "Selection pane", "layers", "List every object on the page." },
                               { "Align objects", "obj-left", "Line up pictures and shapes." },
                               { "Group objects", "group", "Treat several objects as one." },
                               { "Rotate objects", "rotate", "Turn an object around." } });
    auto *pageOptions = soonMenu({ { "Different first page", "file-text", "Use a different header and footer on page one." },
                                   { "Different odd and even pages", "file-text", "Use different headers on left and right pages." },
                                   { "Vertical alignment", "valign-middle", "Centre the text between the top and bottom margin." },
                                   { "Section breaks", "page-break", "Divide the document into sections." } });
    RibbonGroup *ar = page->addGroup(tr("Arrange"));
    ar->addLarge(makeAction(tr("Arrange"), QStringLiteral("layers")), arrange);
    ar->addLarge(makeAction(tr("Page\noptions"), QStringLiteral("file-text")), pageOptions);
}

// ============================================================== References

void WordWorkspace::buildReferences()
{
    RibbonPage *page = m_ribbon->addPage(tr("References"));

    QAction *toc = editAction(tr("Table of\nContents"), QStringLiteral("outline"));
    connect(toc, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->insertTableOfContents(); });
    QAction *update = editAction(tr("Update table"), QStringLiteral("rewrite"));
    connect(update, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->updateTableOfContents(); });
    RibbonGroup *tocGroup = page->addGroup(tr("Table of contents"));
    tocGroup->addLarge(toc);
    tocGroup->beginColumn();
    tocGroup->addSmall(update);
    tocGroup->addSmall(soon(tr("Custom contents"), QStringLiteral("outline"), tr("Choose which levels and what style the table of contents uses.")));

    QAction *endnote = editAction(tr("Insert\nendnote"), QStringLiteral("notes"));
    connect(endnote, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->insertEndnote(); });
    RibbonGroup *notes = page->addGroup(tr("Footnotes"));
    notes->addLarge(endnote);
    notes->beginColumn();
    notes->addSmall(soon(tr("Insert footnote"), QStringLiteral("notes"), tr("Put a note at the bottom of the page where it is referenced.")));
    notes->addSmall(soon(tr("Next footnote"), QStringLiteral("forward"), tr("Jump to the next footnote.")));

    auto *styleMenu = soonMenu({ { "APA", "quote", "American Psychological Association style." }, { "MLA", "quote", "Modern Language Association style." },
                                 { "Chicago", "quote", "Chicago Manual of Style." }, { "Harvard", "quote", "Harvard referencing style." } });
    RibbonGroup *cite = page->addGroup(tr("Citations & bibliography"));
    cite->addLarge(soon(tr("Insert\ncitation"), QStringLiteral("quote"), tr("Cite a book, article or website from your list of sources.")));
    cite->beginColumn();
    cite->addSmall(soon(tr("Manage sources"), QStringLiteral("book"), tr("Add, edit and remove the sources you cite.")));
    cite->addSmall(soon(tr("Bibliography"), QStringLiteral("book"), tr("Insert a list of all cited sources.")));
    cite->addSmall(makeAction(tr("Citation style"), QStringLiteral("quote")), true, styleMenu);

    QAction *caption = editAction(tr("Insert\ncaption"), QStringLiteral("caption"));
    connect(caption, &QAction::triggered, this, [this] { captionDialog(); });
    RibbonGroup *caps = page->addGroup(tr("Captions"));
    caps->addLarge(caption);
    caps->beginColumn();
    caps->addSmall(soon(tr("Table of figures"), QStringLiteral("list-dots"), tr("List all captions of one kind with page numbers.")));
    caps->addSmall(soon(tr("Cross-reference"), QStringLiteral("link"), tr("Refer to a caption, heading or bookmark.")));

    RibbonGroup *index = page->addGroup(tr("Index"));
    index->addLarge(soon(tr("Insert\nindex"), QStringLiteral("index"), tr("Build an alphabetical index of marked words.")));
    index->beginColumn();
    index->addSmall(soon(tr("Mark entry"), QStringLiteral("index"), tr("Mark the selected word for the index.")));
    index->addSmall(soon(tr("Mark citation"), QStringLiteral("scale"), tr("Mark a legal citation.")));
    index->addSmall(soon(tr("Table of authorities"), QStringLiteral("scale"), tr("List the legal citations of the document.")));
}

// ============================================================== Mailings

void WordWorkspace::buildMailings()
{
    RibbonPage *page = m_ribbon->addPage(tr("Mailings"));
    addSoonGroup(page, tr("Create"), { { "Envelopes", "mail", "Print an address on an envelope." }, { "Labels", "tag", "Print address labels." } }, 2);

    auto *start = soonMenu({ { "Letters", "file-text", "Write letters to many people." }, { "Email messages", "mail", "Send personalised emails." },
                             { "Envelopes", "mail", "Merge addresses onto envelopes." }, { "Labels", "tag", "Merge addresses onto labels." },
                             { "Directory", "list-dots", "Make a catalogue or address list." } });
    auto *recipients = soonMenu({ { "Type a new list", "users", "Type a list of people into a small table." },
                                  { "Use an existing list", "users", "Use a spreadsheet, database or contacts file." },
                                  { "Choose from Outlook contacts", "contact", "Pick people from your address book." } });
    RibbonGroup *merge = page->addGroup(tr("Start mail merge"));
    merge->addLarge(makeAction(tr("Start mail\nmerge"), QStringLiteral("merge")), start);
    merge->addLarge(makeAction(tr("Select\nrecipients"), QStringLiteral("users")), recipients);
    merge->beginColumn();
    merge->addSmall(soon(tr("Edit recipient list"), QStringLiteral("edit"), tr("Sort, filter and change the list of recipients.")));

    addSoonGroup(page, tr("Write & insert fields"), { { "Address\nblock", "contact", "Insert a recipient's name and address." },
                                                      { "Greeting\nline", "smile", "Insert a greeting such as Dear Mr. Smith." },
                                                      { "Insert merge\nfield", "braces", "Insert one piece of recipient data." },
                                                      { "Rules", "sliders", "Choose what happens for different recipients." },
                                                      { "Match fields", "link", "Connect your list's columns to the merge fields." } }, 3);
    addSoonGroup(page, tr("Preview results"), { { "Preview\nresults", "eye", "See the merged letters instead of the field names." },
                                                { "Find recipient", "find", "Search the recipients." },
                                                { "Check for errors", "alert", "Find problems before you merge." } }, 1);
    auto *finish = soonMenu({ { "Edit individual documents", "file-text", "Create a document with every merged letter." },
                              { "Print documents", "print", "Print every merged letter." },
                              { "Send email messages", "send", "Email every merged letter." } });
    page->addGroup(tr("Finish"))->addLarge(makeAction(tr("Finish &\nmerge"), QStringLiteral("send")), finish);
}

// ============================================================== Review

void WordWorkspace::extendReview(RibbonPage *page)
{
    RibbonGroup *proof = page->addGroup(tr("Proofing"));
    proof->addLarge(soon(tr("Spelling &\ngrammar"), QStringLiteral("spellcheck"), tr("Find and fix spelling and grammar mistakes."), QKeySequence(Qt::Key_F7)));
    proof->beginColumn();
    proof->addSmall(soon(tr("Editor"), QStringLiteral("edit"), tr("Suggestions to make your writing clearer.")));
    proof->addSmall(soon(tr("Thesaurus"), QStringLiteral("book"), tr("Find words with a similar meaning.")));
    proof->addSmall(soon(tr("Read aloud"), QStringLiteral("volume"), tr("Hear the document read out loud.")));

    QAction *translate = makeAction(tr("Translate"), QStringLiteral("translate"));
    connect(translate, &QAction::triggered, this, [this] { translateSelection(); });
    auto *lang = soonMenu({ { "Set proofing language", "globe", "Choose the language used to check spelling." },
                            { "Language preferences", "settings", "Choose editing and display languages." } });
    RibbonGroup *language = page->addGroup(tr("Language"));
    language->addLarge(translate);
    language->addLarge(makeAction(tr("Language"), QStringLiteral("globe")), lang);

    RibbonGroup *comments = page->addGroup(tr("Comments"));
    comments->addLarge(soon(tr("New\ncomment"), QStringLiteral("comment"), tr("Add a comment next to the selected text.")));
    comments->beginColumn();
    comments->addSmall(soon(tr("Delete comment"), QStringLiteral("trash"), tr("Remove the selected comment.")));
    comments->addSmall(soon(tr("Previous comment"), QStringLiteral("back"), tr("Go to the previous comment.")));
    comments->addSmall(soon(tr("Next comment"), QStringLiteral("forward"), tr("Go to the next comment.")));

    auto *accept = soonMenu({ { "Accept this change", "check", "Keep the change." }, { "Accept all changes", "check", "Keep every change." } });
    auto *reject = soonMenu({ { "Reject this change", "close", "Undo the change." }, { "Reject all changes", "close", "Undo every change." } });
    RibbonGroup *track = page->addGroup(tr("Tracking"));
    track->addLarge(soon(tr("Track\nchanges"), QStringLiteral("track-changes"), tr("Mark every edit so others can review it.")));
    track->beginColumn();
    auto *acceptAct = makeAction(tr("Accept"), QStringLiteral("check"));
    auto *rejectAct = makeAction(tr("Reject"), QStringLiteral("close"));
    track->addSmall(acceptAct, true, accept);
    track->addSmall(rejectAct, true, reject);
    track->addSmall(soon(tr("Previous change"), QStringLiteral("back"), tr("Go to the previous tracked change.")));
    track->beginColumn();
    track->addSmall(soon(tr("Next change"), QStringLiteral("forward"), tr("Go to the next tracked change.")));

    auto *compare = soonMenu({ { "Compare two documents", "compare", "Show what changed between two versions." },
                               { "Combine revisions from several authors", "merge", "Merge edits from several people into one document." } });
    page->addGroup(tr("Compare"))->addLarge(makeAction(tr("Compare"), QStringLiteral("compare")), compare);

    QAction *final = editAction(tr("Mark as\nfinal"), QStringLiteral("flag"));
    connect(final, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->markAsFinal(); });
    RibbonGroup *protect = page->addGroup(tr("Finish"));
    protect->addLarge(final);
    protect->addLarge(soon(tr("Check\naccessibility"), QStringLiteral("accessibility"), tr("Find things that are hard for people with disabilities to read.")));

    auto *cloud = soonMenu({ { "Real-time co-authoring", "users", "Edit a document together at the same time." },
                             { "@Mentions", "at", "Mention a person in a comment." },
                             { "Version history", "history", "See earlier versions of the file." },
                             { "OneDrive", "cloud", "Save and open files in OneDrive." },
                             { "SharePoint", "cloud", "Save and open files in SharePoint." },
                             { "Permissions", "lock", "Choose who can read or edit." },
                             { "Document links", "link", "Share a link to the document." } });
    page->addGroup(tr("Collaboration"))->addLarge(makeAction(tr("Cloud &\nsharing"), QStringLiteral("cloud")), cloud);

    RibbonGroup *speech = page->addGroup(tr("Speech & reading"));
    speech->beginColumn();
    speech->addSmall(soon(tr("Voice typing"), QStringLiteral("mic"), tr("Type with your voice.")));
    speech->addSmall(soon(tr("Immersive reader"), QStringLiteral("book"), tr("A distraction-free view that helps reading.")));
    speech->addSmall(soon(tr("Smart lookup"), QStringLiteral("find"), tr("Look up the selected word on the web.")));
}

// ============================================================== View

void WordWorkspace::extendView(RibbonPage *page)
{
    QAction *printLayout = makeAction(tr("Print layout"), QStringLiteral("layout"));
    connect(printLayout, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->view()->setZoom(1.0); });
    auto *views = new QMenu(this);
    views->addAction(printLayout);
    views->addAction(soon(tr("Web layout"), QStringLiteral("globe"), tr("See the document as a web page.")));
    views->addAction(soon(tr("Outline view"), QStringLiteral("outline"), tr("Show only headings so you can rearrange sections.")));
    views->addAction(soon(tr("Draft view"), QStringLiteral("file-text"), tr("A simple view without page edges.")));
    RibbonGroup *v = page->addGroup(tr("Views"));
    v->addLarge(makeAction(tr("Document\nviews"), QStringLiteral("layout")), views);

    QAction *onePage = makeAction(tr("One page"), QStringLiteral("one-page"));
    connect(onePage, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->view()->fitPages(1, true); });
    QAction *multiPage = makeAction(tr("Multiple pages"), QStringLiteral("multi-page"));
    connect(multiPage, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->view()->fitPages(2, true); });
    RibbonGroup *zoom = page->addGroup(tr("Page zoom"));
    zoom->beginColumn();
    zoom->addSmall(onePage);
    zoom->addSmall(multiPage);
    zoom->addSmall(soon(tr("Gridlines"), QStringLiteral("ruler-grid"), tr("Show a grid to line up objects.")));

    auto *window = soonMenu({ { "New window", "window-new", "Open the same document in a second window." },
                              { "Arrange all", "windows", "Tile all open windows." },
                              { "Split", "split-h", "Split the window to see two parts of a document." },
                              { "View side by side", "split-v", "Compare two documents next to each other." },
                              { "Synchronous scrolling", "sync", "Scroll two documents together." },
                              { "Switch windows", "windows", "Switch to another open window." } });
    page->addGroup(tr("Window"))->addLarge(makeAction(tr("Window"), QStringLiteral("windows")), window);
    page->addGroup(tr("Macros"))->addLarge(soon(tr("Macros"), QStringLiteral("macro"), tr("Record and run macros to automate tasks.")));
}

// ============================================================== Developer

void WordWorkspace::buildDeveloper()
{
    RibbonPage *page = m_ribbon->addPage(tr("Developer"));
    addSoonGroup(page, tr("Code"), { { "Visual\nBasic", "code", "Write macros in the Visual Basic editor." }, { "Macros", "macro", "Run, edit and delete macros." },
                                     { "Record macro", "play-circle", "Record your actions as a macro." }, { "Macro security", "shield", "Choose which macros may run." } }, 2);
    addSoonGroup(page, tr("Controls"), { { "Content controls", "content-control", "Boxes for text, dates and choices that others can fill in." },
                                         { "Legacy forms", "form", "Check boxes and text fields for old-style forms." },
                                         { "Design mode", "edit", "Edit the controls instead of using them." } }, 1);
    addSoonGroup(page, tr("Templates"), { { "Building blocks", "blocks", "Reusable pieces of text and layout." },
                                          { "Document template", "template", "Attach a template to this document." },
                                          { "XML mapping pane", "code", "Connect content controls to XML data." } }, 1);
    addSoonGroup(page, tr("Protect"), { { "Digital signature", "pen-line", "Sign the document so others know it is yours." },
                                        { "Restrict formatting", "lock", "Allow only certain styles." },
                                        { "Password protect", "key", "Ask for a password to open the file." },
                                        { "Encrypt", "lock", "Scramble the file so only people with the password can read it." },
                                        { "Protected view", "eye", "Open files from the internet read-only." },
                                        { "Block macros", "ban", "Never run macros from untrusted files." } }, 2);
    addSoonGroup(page, tr("Tools"), { { "Compatibility checker", "check", "Find features older Word versions cannot show." },
                                      { "Document inspector", "find", "Find hidden data and personal information." },
                                      { "Remove personal info", "trash", "Delete the author name and other hidden details." },
                                      { "AutoCorrect", "spellcheck", "Fix common typing mistakes automatically." },
                                      { "AutoText", "blocks", "Insert saved phrases with a few keys." },
                                      { "Field codes", "braces", "Insert dates, page numbers and other live fields." },
                                      { "Custom ribbon", "settings", "Choose which buttons appear on the ribbon." },
                                      { "Custom shortcuts", "keyboard", "Assign your own keyboard shortcuts." },
                                      { "Master documents", "layers", "Combine several files into one long document." } }, 0);
}

// ============================================================== Copilot / smart features

void WordWorkspace::buildCopilot()
{
    RibbonPage *page = m_ribbon->addPage(tr("Copilot"));
    addSoonGroup(page, tr("Write with AI"), { { "Copilot", "cleanup", "An assistant that helps you write, edit and understand documents." },
                                              { "Draft with\nCopilot", "cleanup", "Create a first draft from a short description." },
                                              { "Rewrite", "rewrite", "Say the same thing in a different way." },
                                              { "Summarize", "summarize", "Turn a long text into a short summary." } }, 4);
    addSoonGroup(page, tr("Improve"), { { "Grammar suggestions", "spellcheck", "Fix grammar and wording as you type." },
                                        { "Editor suggestions", "edit", "Ideas to make your text clearer and shorter." },
                                        { "Translate with AI", "translate", "Translate whole documents." },
                                        { "Accessibility tips", "accessibility", "Advice for making the document easier to read." } }, 0);
}

// ============================================================== dialogs of the working features

void WordWorkspace::coverPageDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Cover page"), tr("Adds a title page at the start of the document."), QStringLiteral("cover-page"));
    auto *title = new QLineEdit(&dlg);
    title->setPlaceholderText(tr("Document title"));
    auto *subtitle = new QLineEdit(&dlg);
    auto *author = new QLineEdit(&dlg);
    auto *date = new QLineEdit(QLocale().toString(QDate::currentDate(), QLocale::LongFormat), &dlg);
    auto *style = new QComboBox(&dlg);
    style->addItems({ tr("Classic (centred, blue)"), tr("Modern (left, green)"), tr("Minimal (centred, dark)") });
    dlg.form()->addRow(tr("Title"), title);
    dlg.form()->addRow(tr("Subtitle"), subtitle);
    dlg.form()->addRow(tr("Author"), author);
    dlg.form()->addRow(tr("Date"), date);
    dlg.form()->addRow(tr("Style"), style);
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() != QDialog::Accepted) return;
    d->insertCoverPage(title->text().trimmed().isEmpty() ? tr("Document title") : title->text().trimmed(), subtitle->text().trimmed(),
                       author->text().trimmed(), date->text().trimmed(), style->currentIndex());
}

void WordWorkspace::signatureDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Signature line"), tr("Adds a line for someone to sign."), QStringLiteral("pen-line"));
    auto *name = new QLineEdit(&dlg);
    name->setPlaceholderText(tr("Signer name"));
    auto *role = new QLineEdit(&dlg);
    role->setPlaceholderText(tr("Job title (optional)"));
    dlg.form()->addRow(tr("Name"), name);
    dlg.form()->addRow(tr("Title"), role);
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() == QDialog::Accepted) d->insertSignatureLine(name->text().trimmed(), role->text().trimmed());
}

void WordWorkspace::bookmarkDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Bookmarks"), tr("Select text in the document, give it a name, and jump back to it later."), QStringLiteral("bookmark"));
    auto *name = new QLineEdit(&dlg);
    name->setPlaceholderText(tr("Bookmark name"));
    auto *list = new QListWidget(&dlg);
    list->setMinimumHeight(150);
    auto refresh = [d, list] {
        list->clear();
        list->addItems(d->bookmarks());
    };
    refresh();
    connect(list, &QListWidget::currentTextChanged, name, [name](const QString &t) { if (!t.isEmpty()) name->setText(t); });
    dlg.content()->addWidget(name);
    dlg.content()->addWidget(list);
    dlg.addButton(tr("Add"), [&] {
        const QString n = name->text().trimmed().replace(QLatin1Char(' '), QLatin1Char('_'));
        if (!n.isEmpty() && d->addBookmark(n)) refresh();
    });
    dlg.addButton(tr("Go to"), [&] {
        if (list->currentItem() && d->goToBookmark(list->currentItem()->text())) dlg.accept();
    });
    dlg.addButton(tr("Delete"), [&] {
        if (!list->currentItem()) return;
        d->deleteBookmark(list->currentItem()->text());
        refresh();
    });
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::captionDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Insert caption"), tr("Adds a numbered caption to the paragraph where the cursor is."), QStringLiteral("caption"));
    auto *label = new QComboBox(&dlg);
    label->addItems({ tr("Figure"), tr("Table"), tr("Equation"), tr("Chart") });
    auto *text = new QLineEdit(&dlg);
    text->setPlaceholderText(tr("Caption text (optional)"));
    auto *position = new QComboBox(&dlg);
    position->addItems({ tr("Below the paragraph"), tr("Above the paragraph") });
    dlg.form()->addRow(tr("Label"), label);
    dlg.form()->addRow(tr("Text"), text);
    dlg.form()->addRow(tr("Position"), position);
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() == QDialog::Accepted) d->insertCaption(label->currentText(), text->text(), position->currentIndex() == 1);
}

void WordWorkspace::watermarkDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    PageSetup ps = d->pageSetup();
    QColor color = ps.watermarkColor;
    bool remove = false;
    ThemedDialog dlg(window(), tr("Watermark"), tr("Faint text behind every page. It shows on screen and in PDF export."), QStringLiteral("watermark"));
    auto *text = new QComboBox(&dlg);
    text->setEditable(true);
    text->addItems({ tr("CONFIDENTIAL"), tr("DRAFT"), tr("DO NOT COPY"), tr("SAMPLE"), tr("URGENT"), tr("ASAP") });
    text->setCurrentText(ps.watermarkText.isEmpty() ? tr("CONFIDENTIAL") : ps.watermarkText);
    auto *size = new QSpinBox(&dlg);
    size->setRange(24, 240);
    size->setSuffix(tr(" pt"));
    size->setValue(ps.watermarkSize);
    auto *diagonal = new QCheckBox(tr("Diagonal"), &dlg);
    diagonal->setChecked(ps.watermarkDiagonal);
    dlg.form()->addRow(tr("Text"), text);
    dlg.form()->addRow(tr("Size"), size);
    dlg.form()->addRow(tr("Colour"), colorButton(&dlg, &color));
    dlg.form()->addRow(QString(), diagonal);
    dlg.addButton(tr("Remove watermark"), [&] {
        remove = true;
        dlg.accept();
    });
    dlg.addOkCancel(tr("Apply"));
    if (dlg.exec() != QDialog::Accepted) return;
    ps.watermarkText = remove ? QString() : text->currentText().trimmed();
    ps.watermarkColor = color;
    ps.watermarkSize = size->value();
    ps.watermarkDiagonal = diagonal->isChecked();
    d->setPageSetup(ps);
    touch(d);
}

void WordWorkspace::pageBorderDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    PageSetup ps = d->pageSetup();
    QColor color = ps.pageBorderColor;
    ThemedDialog dlg(window(), tr("Page borders"), tr("A frame inside the margins of every page."), QStringLiteral("page-border"));
    auto *show = new QCheckBox(tr("Show a page border"), &dlg);
    show->setChecked(ps.pageBorder);
    auto *width = new QSpinBox(&dlg);
    width->setRange(1, 12);
    width->setSuffix(tr(" px"));
    width->setValue(qRound(ps.pageBorderWidth));
    dlg.form()->addRow(QString(), show);
    dlg.form()->addRow(tr("Width"), width);
    dlg.form()->addRow(tr("Colour"), colorButton(&dlg, &color));
    dlg.addOkCancel(tr("Apply"));
    if (dlg.exec() != QDialog::Accepted) return;
    ps.pageBorder = show->isChecked();
    ps.pageBorderWidth = width->value();
    ps.pageBorderColor = color;
    d->setPageSetup(ps);
    touch(d);
}

void WordWorkspace::propertiesDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    const WordDocument::Stats s = d->stats();
    ThemedDialog dlg(window(), tr("Document properties"), d->displayName(), QStringLiteral("info"));
    auto addRow = [&](const QString &key, const QString &value) {
        auto *l = new QLabel(value, &dlg);
        l->setWordWrap(true);
        l->setTextInteractionFlags(Qt::TextSelectableByMouse);
        dlg.form()->addRow(key, l);
    };
    const QString path = d->filePath();
    const QFileInfo fi(path);
    const QString dash = QString::fromUtf8("—");
    addRow(tr("Name"), d->displayName());
    addRow(tr("Location"), path.isEmpty() ? tr("Not saved yet") : QDir::toNativeSeparators(fi.absolutePath()));
    addRow(tr("File size"), path.isEmpty() ? dash : QLocale().formattedDataSize(fi.size()));
    addRow(tr("Last saved"), path.isEmpty() ? dash : QLocale().toString(fi.lastModified(), QLocale::ShortFormat));
    addRow(tr("Pages"), QString::number(s.pages));
    addRow(tr("Words"), QString::number(s.words));
    addRow(tr("Characters"), tr("%1 (%2 without spaces)").arg(s.chars).arg(s.charsNoSpaces));
    addRow(tr("Paragraphs"), QString::number(s.paragraphs));
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::translateSelection()
{
    auto *d = wordDoc();
    if (!d) return;
    QString text = d->view()->edit()->textCursor().selectedText();
    text.replace(QChar(0x2029), QLatin1Char('\n'));
    text = text.trimmed();
    if (text.isEmpty()) {
        ThemedDialog info(window(), tr("Translate"), tr("Select the text you want to translate first."), QStringLiteral("translate"));
        info.addCloseButton(tr("OK"));
        info.exec();
        return;
    }
    ThemedDialog dlg(window(), tr("Translate"), tr("Opens Google Translate in your web browser."), QStringLiteral("translate"));
    auto *body = new QLabel(tr("The selected text will be sent to translate.google.com. Continue?"), &dlg);
    body->setWordWrap(true);
    dlg.content()->addWidget(body);
    dlg.addOkCancel(tr("Translate"));
    if (dlg.exec() != QDialog::Accepted) return;
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(text.left(4000)));
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://translate.google.com/?sl=auto&tl=en&op=translate&text=") + encoded));
}
