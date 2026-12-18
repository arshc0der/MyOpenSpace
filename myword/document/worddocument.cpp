#include "worddocument.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QClipboard>
#include <QCursor>
#include <QMenu>
#include <QTextDocumentFragment>
#include <QTextTableCell>
#include <QDateTime>
#include <QLocale>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFormLayout>
#include <QCursor>
#include <QDir>
#include <QRegion>
#include <functional>
#include "core/thememanager.h"
#include <QImage>
#include <QPixmap>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSpinBox>
#include <QStringConverter>
#include <QTextCursor>
#include <QAbstractTextDocumentLayout>
#include <QPainter>
#include <QTextBlock>
#include <QTextLayout>
#include <QTimer>
#include <QTextDocument>
#include <QTextOption>
#include <QMap>
#include <QPen>
#include <algorithm>
#include <QTextDocumentWriter>
#include <QTextEdit>
#include <QTextList>
#include <QTextTable>
#include <QUuid>
#include <QVBoxLayout>

#include "core/autosavemanager.h"
#include "core/filemanager.h"
#include "core/fileio.h"
#include "myword/editor/findbar.h"
#include "myword/editor/ruler.h"
#include "myword/editor/pageview.h"
#include "myword/importexport/docxio.h"
#include "myword/importexport/htmlio.h"
#include "myword/importexport/pdfexport.h"
#include "ui/widgets/menustyle.h"
#include "ui/widgets/toast.h"

namespace {
QFont defaultDocFont()
{
    const QStringList have = QFontDatabase::families();
    for (const char *f : { "Calibri", "Segoe UI", "Arial", "Helvetica", "Noto Sans", "DejaVu Sans" })
        if (have.contains(QLatin1String(f))) return QFont(QLatin1String(f), 11);
    return QFont(QFontDatabase::systemFont(QFontDatabase::GeneralFont).family(), 11);
}

QString decodeText(const QByteArray &d)
{
    if (auto enc = QStringConverter::encodingForData(d)) { QStringDecoder dec(*enc); return dec(d); } // BOM present
    QStringDecoder utf8(QStringConverter::Utf8);
    const QString s = utf8(d);
    if (!utf8.hasError()) return s;
    return QString::fromLocal8Bit(d);
}

// The eight resize handles drawn over a selected picture. Only the handles and a thin frame take mouse events,
// so clicks inside the picture still reach the text. Corner handles keep the proportions, side handles stretch.
class ImageHandles : public QWidget
{
public:
    std::function<void(qreal, qreal, bool)> resized; // new width, new height, true when the drag has ended

    explicit ImageHandles(QWidget *parent) : QWidget(parent)
    {
        setMouseTracking(true);
        hide();
    }

    void track(const QRectF &image, qreal zoom)
    {
        m_zoom = qMax<qreal>(0.1, zoom);
        m_size = image.size();
        const QRect area = image.adjusted(-kMargin, -kMargin, kMargin, kMargin).toAlignedRect();
        setGeometry(area);
        m_inner = image.translated(-QPointF(area.topLeft()));
        QRegion mask;
        for (int i = 0; i < 8; ++i) mask += handleRect(i).adjusted(-1, -1, 1, 1).toAlignedRect();
        const QRect in = m_inner.toAlignedRect();
        mask += QRect(in.left() - 1, in.top() - 1, in.width() + 2, 2);
        mask += QRect(in.left() - 1, in.bottom() - 1, in.width() + 2, 2);
        mask += QRect(in.left() - 1, in.top() - 1, 2, in.height() + 2);
        mask += QRect(in.right() - 1, in.top() - 1, 2, in.height() + 2);
        setMask(mask);
        show();
        raise();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QColor accent = ThemeManager::instance().palette().accent;
        p.setPen(QPen(accent, 2));
        p.setBrush(Qt::NoBrush);
        p.drawRect(m_inner);
        p.setPen(QPen(accent, 1.5));
        p.setBrush(Qt::white);
        for (int i = 0; i < 8; ++i) p.drawRoundedRect(handleRect(i), 2, 2);
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() != Qt::LeftButton) return;
        m_drag = hit(e->position());
        if (m_drag < 0) return;
        m_start = e->globalPosition();
        m_startSize = m_size;
        m_moved = false;
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (m_drag < 0) {
            const int h = hit(e->position());
            setCursor(h == 0 || h == 4 ? Qt::SizeFDiagCursor : h == 2 || h == 6 ? Qt::SizeBDiagCursor : h == 1 || h == 5 ? Qt::SizeVerCursor : Qt::SizeHorCursor);
            return;
        }
        static const int sx[8] = { -1, 0, 1, 1, 1, 0, -1, -1 };
        static const int sy[8] = { -1, -1, -1, 0, 1, 1, 1, 0 };
        const QPointF d = (e->globalPosition() - m_start) / m_zoom;
        qreal w = m_startSize.width() + sx[m_drag] * d.x();
        qreal h = m_startSize.height() + sy[m_drag] * d.y();
        if (sx[m_drag] != 0 && sy[m_drag] != 0) { // corners keep the proportions
            const qreal s = qMax(w / m_startSize.width(), h / m_startSize.height());
            w = m_startSize.width() * s;
            h = m_startSize.height() * s;
        }
        m_lastW = qMax<qreal>(16, w);
        m_lastH = qMax<qreal>(16, h);
        m_moved = true;
        if (resized) resized(m_lastW, m_lastH, false);
    }
    void mouseReleaseEvent(QMouseEvent *) override
    {
        const bool moved = m_moved;
        m_drag = -1;
        m_moved = false;
        if (moved && resized) resized(m_lastW, m_lastH, true);
    }

private:
    static constexpr int kMargin = 8;
    static constexpr int kHandle = 10;
    QPointF handleCenter(int i) const
    {
        const QRectF &r = m_inner;
        switch (i) {
        case 0: return r.topLeft();
        case 1: return QPointF(r.center().x(), r.top());
        case 2: return r.topRight();
        case 3: return QPointF(r.right(), r.center().y());
        case 4: return r.bottomRight();
        case 5: return QPointF(r.center().x(), r.bottom());
        case 6: return r.bottomLeft();
        default: return QPointF(r.left(), r.center().y());
        }
    }
    QRectF handleRect(int i) const
    {
        const QPointF c = handleCenter(i);
        return QRectF(c.x() - kHandle / 2.0, c.y() - kHandle / 2.0, kHandle, kHandle);
    }
    int hit(const QPointF &p) const
    {
        for (int i = 0; i < 8; ++i)
            if (handleRect(i).adjusted(-3, -3, 3, 3).contains(p)) return i;
        return -1;
    }

    QRectF m_inner;
    QSizeF m_size, m_startSize;
    QPointF m_start;
    qreal m_zoom = 1, m_lastW = 0, m_lastH = 0;
    int m_drag = -1;
    bool m_moved = false;
};

bool isTextExt(const QString &ext) { return ext != "docx" && ext != "html" && ext != "htm" && ext != "md" && ext != "markdown"; }
}

WordDocument::WordDocument(QWidget *parent) : DocumentView(parent)
{
    static int counter = 0;
    m_untitled = tr("Document %1").arg(++counter);
    m_id = QStringLiteral("word-") + QUuid::createUuid().toString(QUuid::Id128);

    m_view = new PageView(this);
    m_edit = m_view->edit();
    m_find = new FindBar(m_edit, this);
    m_find->hide();
    m_ruler = new Ruler(m_view, this);
    auto *col = new QVBoxLayout(this);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(0);
    col->addWidget(m_find);
    col->addWidget(m_ruler);
    col->addWidget(m_view, 1);

    m_edit->document()->setDefaultFont(defaultDocFont());
    m_edit->setFont(defaultDocFont());
    m_edit->viewport()->installEventFilter(this);
    m_edit->installEventFilter(this); // Ctrl+Enter inserts a page break
    m_edit->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_edit, &QWidget::customContextMenuRequested, this, [this] { showContextMenu(); });

    auto *handles = new ImageHandles(m_edit->viewport());
    m_handles = handles;
    handles->resized = [this](qreal w, qreal h, bool finished) {
        setImageDisplaySize(w, h, m_resizing); // one drag is one undo step
        m_resizing = !finished;
    };
    connect(m_edit, &QTextEdit::selectionChanged, this, [this] { updateImageHandles(); });
    connect(m_edit->document(), &QTextDocument::contentsChanged, this, [this] { QTimer::singleShot(0, this, [this] { updateImageHandles(); }); });
    connect(m_view, &PageView::zoomChanged, this, [this] { updateImageHandles(); });

    m_statsTimer.setSingleShot(true);
    m_statsTimer.setInterval(300);
    connect(&m_statsTimer, &QTimer::timeout, this, &DocumentView::statusChanged);
    connect(m_edit->document(), &QTextDocument::contentsChanged, this, [this] { m_statsTimer.start(); });
    connect(m_edit->document(), &QTextDocument::modificationChanged, this, [this] { emit modifiedChanged(); });
    connect(m_edit, &QTextEdit::cursorPositionChanged, this, [this] { m_view->ensureCursorVisible(); emit stateChanged(); emit statusChanged(); });
    connect(m_edit, &QTextEdit::currentCharFormatChanged, this, [this] { emit stateChanged(); });
    connect(m_edit, &QTextEdit::copyAvailable, this, [this] { emit stateChanged(); });
    connect(m_edit, &QTextEdit::undoAvailable, this, [this] { emit stateChanged(); });
    connect(m_edit, &QTextEdit::redoAvailable, this, [this] { emit stateChanged(); });
    connect(m_edit, &QTextEdit::selectionChanged, this, [this] { emit statusChanged(); });
    connect(m_view, &PageView::zoomChanged, this, [this] { emit statusChanged(); });

    AutosaveManager::instance().registerDocument(
        m_id, [this] { return HtmlIO::write(m_edit->document()); }, [this] { return isModified(); });
}

WordDocument::~WordDocument() { AutosaveManager::instance().unregisterDocument(m_id, false); }

QString WordDocument::displayName() const { return m_path.isEmpty() ? m_untitled : QFileInfo(m_path).fileName(); }
bool WordDocument::isModified() const { return m_edit->document()->isModified(); }
void WordDocument::aboutToClose() { AutosaveManager::instance().unregisterDocument(m_id, true); }

void WordDocument::activated()
{
    m_view->focusEditor();
    emit stateChanged();
    emit statusChanged();
}

void WordDocument::setViewMode(bool on)
{
    m_viewMode = on;
    applyViewMode();
    emit viewModeChanged();
}

void WordDocument::applyViewMode()
{
    m_edit->setReadOnly(m_viewMode);
    m_edit->setTextInteractionFlags(m_viewMode ? (Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard | Qt::LinksAccessibleByMouse)
                                               : Qt::TextEditorInteraction);
    m_find->setReadOnly(m_viewMode);
}

// ------------------------------------------------------------------ open / save
void WordDocument::load(const QString &path, bool viewMode)
{
    m_path = path;
    m_viewMode = viewMode;
    applyViewMode();
    emit titleChanged();
    FileIO::readAsync(path, this, [this, path](const QByteArray &data, const QString &err) {
        QString perr = err;
        if (!err.isEmpty() || !parseBytes(path, data, &perr)) { emit loadFinished(false, perr); return; }
        m_edit->document()->setModified(false);
        m_edit->document()->clearUndoRedoStacks();
        emit titleChanged();
        emit viewModeChanged();
        emit statusChanged();
        emit loadFinished(true, QString());
    });
}

bool WordDocument::parseBytes(const QString &path, const QByteArray &data, QString *error)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    QTextDocument *doc = m_edit->document();
    if (ext == "docx") {
        PageSetup ps = pageSetup();
        if (!DocxIO::read(data, doc, &ps, error)) return false;
        setPageSetup(ps);
    } else if (ext == "html" || ext == "htm") {
        HtmlIO::read(data, doc);
    } else if (ext == "md" || ext == "markdown") {
        doc->setMarkdown(decodeText(data));
    } else {
        doc->setPlainText(decodeText(data));
    }
    doc->setDefaultFont(defaultDocFont());
    return true;
}

void WordDocument::loadRecovery(const QByteArray &html, const QString &id)
{
    AutosaveManager::instance().unregisterDocument(m_id, false);
    m_id = id;
    HtmlIO::read(html, m_edit->document());
    m_edit->document()->setModified(true);
    AutosaveManager::instance().registerDocument(
        m_id, [this] { return HtmlIO::write(m_edit->document()); }, [this] { return isModified(); });
    emit message(tr("Recovered an unsaved document."), Toast::Info);
}

bool WordDocument::writeFile(const QString &path, QString *error)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    QTextDocument *doc = m_edit->document();
    QByteArray bytes;
    if (ext == "pdf") return PdfExport::write(doc, pageSetup(), path, error);
    if (ext == "odt") {
        QTextDocumentWriter w(path, "ODF");
        if (!w.write(doc)) { if (error) *error = tr("Could not write the ODT file."); return false; }
        return true;
    }
    if (ext == "docx") {
        bytes = DocxIO::write(doc, pageSetup());
        if (bytes.isEmpty()) { if (error) *error = tr("Could not create the DOCX file."); return false; }
    } else if (ext == "html" || ext == "htm") bytes = HtmlIO::write(doc);
    else if (ext == "md" || ext == "markdown") bytes = doc->toMarkdown().toUtf8();
    else bytes = doc->toPlainText().toUtf8();

    QSaveFile f(path); // atomic replace: a crash never leaves a half-written file
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size() || !f.commit()) {
        if (error) *error = f.errorString();
        return false;
    }
    return true;
}

bool WordDocument::saveToPath(const QString &path)
{
    QString err;
    if (!writeFile(path, &err)) { emit message(tr("Save failed: %1").arg(err), Toast::Error); return false; }
    m_path = path;
    m_edit->document()->setModified(false);
    FileManager::instance().addRecent(path);
    emit titleChanged();
    emit message(tr("Saved %1").arg(QFileInfo(path).fileName()), Toast::Success);
    return true;
}

bool WordDocument::save()
{
    if (m_path.isEmpty()) return saveAs();
    if (m_viewMode) setViewMode(false);
    return saveToPath(m_path);
}

bool WordDocument::saveAs()
{
    const QString dir = QSettings().value(QStringLiteral("files/lastDir")).toString();
    const QString base = m_path.isEmpty() ? m_untitled : QFileInfo(m_path).completeBaseName();
    QString selected;
    QString path = QFileDialog::getSaveFileName(this, tr("Save As"), dir + QLatin1Char('/') + base,
        tr("Word Document (*.docx);;Web Page (*.html);;Markdown (*.md);;Plain Text (*.txt)"), &selected);
    if (path.isEmpty()) return false;
    if (QFileInfo(path).suffix().isEmpty()) {
        const QRegularExpressionMatch m = QRegularExpression(QStringLiteral("\\*\\.(\\w+)")).match(selected);
        path += QLatin1Char('.') + (m.hasMatch() ? m.captured(1) : QStringLiteral("docx"));
    }
    QSettings().setValue(QStringLiteral("files/lastDir"), QFileInfo(path).absolutePath());
    return saveToPath(path);
}

bool WordDocument::exportTo(const QString &path)
{
    QString err;
    if (!writeFile(path, &err)) { emit message(tr("Export failed: %1").arg(err), Toast::Error); return false; }
    emit message(tr("Exported %1").arg(QFileInfo(path).fileName()), Toast::Success);
    return true;
}

void WordDocument::exportDialog(const QString &suffix)
{
    static const QHash<QString, QString> names = { { "pdf", "PDF Document" }, { "docx", "Word Document" }, { "html", "Web Page" },
                                                   { "md", "Markdown" }, { "txt", "Plain Text" }, { "odt", "OpenDocument Text" } };
    const QString dir = QSettings().value(QStringLiteral("files/lastDir")).toString();
    const QString base = m_path.isEmpty() ? m_untitled : QFileInfo(m_path).completeBaseName();
    const QString path = QFileDialog::getSaveFileName(this, tr("Export as %1").arg(names.value(suffix)),
        dir + QLatin1Char('/') + base + QLatin1Char('.') + suffix, tr("%1 (*.%2)").arg(names.value(suffix), suffix));
    if (!path.isEmpty()) exportTo(path);
}

// ------------------------------------------------------------------ state
PageSetup WordDocument::pageSetup() const { return m_view->pageSetup(); }
void WordDocument::setPageSetup(const PageSetup &ps) { m_view->setPageSetup(ps); m_ruler->refresh(); emit statusChanged(); }
void WordDocument::setRulerVisible(bool on) { m_ruler->setVisible(on); }
bool WordDocument::rulerVisible() const { return m_ruler->isVisibleTo(const_cast<WordDocument *>(this)); }
void WordDocument::setPageNumbers(bool on) { PageSetup ps = pageSetup(); ps.pageNumbers = on; setPageSetup(ps); }

WordDocument::FormatState WordDocument::formatState() const
{
    FormatState s;
    const QTextCharFormat cf = m_edit->currentCharFormat();
    const QTextCursor c = m_edit->textCursor();
    s.bold = cf.fontWeight() >= static_cast<int>(QFont::Bold);
    s.italic = cf.fontItalic();
    s.underline = cf.fontUnderline();
    s.strike = cf.fontStrikeOut();
    s.family = cf.hasProperty(QTextFormat::FontFamilies) ? cf.fontFamilies().toStringList().value(0) : cf.stringProperty(QTextFormat::FontFamily);
    if (s.family.isEmpty()) s.family = m_edit->document()->defaultFont().family();
    s.size = cf.hasProperty(QTextFormat::FontPointSize) ? cf.fontPointSize() : m_edit->document()->defaultFont().pointSizeF();
    s.align = m_edit->alignment();
    if (QTextList *l = c.currentList()) s.listStyle = l->format().style();
    s.heading = c.blockFormat().headingLevel();
    s.inTable = c.currentTable() != nullptr;
    s.hasSelection = c.hasSelection();
    s.canUndo = m_edit->document()->isUndoAvailable();
    s.canRedo = m_edit->document()->isRedoAvailable();
    return s;
}

WordDocument::Stats WordDocument::stats() const
{
    Stats s;
    const QString text = m_edit->document()->toPlainText();
    s.chars = text.size();
    s.paragraphs = m_edit->document()->blockCount();
    bool inWord = false;
    for (QChar ch : text) {
        const bool space = ch.isSpace();
        if (!space) { ++s.charsNoSpaces; if (!inWord) { ++s.words; inWord = true; } }
        else inWord = false;
    }
    s.pages = m_view->pageCount();
    s.page = m_view->pageOfCursor();
    return s;
}

// ------------------------------------------------------------------ editing commands
void WordDocument::setFontFamily(const QString &f) { QTextCharFormat cf; cf.setFontFamilies({ f }); m_edit->mergeCurrentCharFormat(cf); }
void WordDocument::setFontSize(qreal pt) { if (pt < 1) return; QTextCharFormat cf; cf.setFontPointSize(pt); m_edit->mergeCurrentCharFormat(cf); }
void WordDocument::setBold(bool on) { QTextCharFormat cf; cf.setFontWeight(on ? QFont::Bold : QFont::Normal); m_edit->mergeCurrentCharFormat(cf); }
void WordDocument::setItalic(bool on) { QTextCharFormat cf; cf.setFontItalic(on); m_edit->mergeCurrentCharFormat(cf); }
void WordDocument::setUnderline(bool on) { QTextCharFormat cf; cf.setFontUnderline(on); m_edit->mergeCurrentCharFormat(cf); }
void WordDocument::setStrike(bool on) { QTextCharFormat cf; cf.setFontStrikeOut(on); m_edit->mergeCurrentCharFormat(cf); }
void WordDocument::setTextColor(const QColor &c) { QTextCharFormat cf; cf.setForeground(c); m_edit->mergeCurrentCharFormat(cf); }
void WordDocument::setHighlight(const QColor &c, bool clear)
{
    QTextCharFormat cf;
    cf.setBackground(clear ? QBrush(Qt::NoBrush) : QBrush(c));
    m_edit->mergeCurrentCharFormat(cf);
}

void WordDocument::clearFormatting()
{
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    c.setCharFormat(QTextCharFormat());
    QTextBlockFormat bf;
    bf.setAlignment(Qt::AlignLeft);
    c.mergeBlockFormat(bf);
    c.endEditBlock();
    m_edit->setCurrentCharFormat(QTextCharFormat());
}

void WordDocument::setAlignment(Qt::Alignment a) { m_edit->setAlignment(a); emit stateChanged(); }

void WordDocument::blocksInSelection(const std::function<void(const QTextBlock &)> &fn) const
{
    const QTextCursor c = m_edit->textCursor();
    const int start = c.selectionStart(), end = c.hasSelection() ? c.selectionEnd() - 1 : c.selectionEnd();
    for (QTextBlock b = m_edit->document()->findBlock(start); b.isValid() && b.position() <= end; b = b.next()) fn(b);
}

void WordDocument::toggleList(QTextListFormat::Style style)
{
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    QTextList *existing = c.currentList();
    if (existing && existing->format().style() == style) {
        blocksInSelection([&](const QTextBlock &b) {
            if (QTextList *l = b.textList()) l->remove(b);
            QTextCursor bc(b);
            QTextBlockFormat bf = bc.blockFormat();
            bf.setIndent(0);
            bc.setBlockFormat(bf);
        });
    } else {
        QTextListFormat lf;
        lf.setStyle(style);
        lf.setIndent(existing ? existing->format().indent() : 1);
        QTextList *list = nullptr;
        blocksInSelection([&](const QTextBlock &b) {
            if (!list) { QTextCursor bc(b); list = bc.createList(lf); }
            else list->add(b);
        });
    }
    c.endEditBlock();
    emit stateChanged();
}

void WordDocument::changeIndent(int delta)
{
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    QTextList *list = nullptr;
    blocksInSelection([&](const QTextBlock &b) {
        if (QTextList *l = b.textList()) {
            QTextListFormat lf = l->format();
            lf.setIndent(qBound(1, lf.indent() + delta, 9));
            if (!list) { QTextCursor bc(b); list = bc.createList(lf); } else list->add(b);
        } else {
            QTextCursor bc(b);
            QTextBlockFormat bf = bc.blockFormat();
            bf.setIndent(qBound(0, bf.indent() + delta, 8));
            bc.setBlockFormat(bf);
        }
    });
    c.endEditBlock();
}

void WordDocument::setLineSpacing(qreal percent)
{
    QTextBlockFormat bf;
    bf.setLineHeight(percent, QTextBlockFormat::ProportionalHeight);
    QTextCursor c = m_edit->textCursor();
    c.mergeBlockFormat(bf);
}

void WordDocument::setParagraphSpacing(qreal before, qreal after)
{
    QTextBlockFormat bf;
    if (before >= 0) bf.setTopMargin(before * 96.0 / 72.0);
    if (after >= 0) bf.setBottomMargin(after * 96.0 / 72.0);
    QTextCursor c = m_edit->textCursor();
    c.mergeBlockFormat(bf);
}

void WordDocument::applyStyle(int idx)
{
    static const struct { qreal pt; bool bold, italic; int heading; const char *color; } styles[] = {
        { 11, false, false, 0, nullptr }, { 28, true, false, 0, nullptr }, { 20, true, false, 1, nullptr },
        { 16, true, false, 2, nullptr }, { 13, true, false, 3, nullptr }, { 11, false, true, 0, "#5B6475" } };
    if (idx < 0 || idx > 5) return;
    const auto &s = styles[idx];
    QTextCharFormat cf;
    cf.setFontPointSize(s.pt);
    cf.setFontWeight(s.bold ? QFont::Bold : QFont::Normal);
    cf.setFontItalic(s.italic);
    cf.setForeground(s.color ? QBrush(QColor(QLatin1String(s.color))) : QBrush(QColor("#1B1E27")));
    QTextBlockFormat bf;
    bf.setHeadingLevel(s.heading);
    bf.setTopMargin(s.heading ? 12 : 0);
    bf.setBottomMargin(s.heading ? 6 : 0);
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    c.mergeBlockFormat(bf);
    QTextCursor sel = c;
    sel.setPosition(c.selectionStart());
    sel.movePosition(QTextCursor::StartOfBlock);
    sel.setPosition(c.selectionEnd(), QTextCursor::KeepAnchor);
    sel.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    sel.mergeCharFormat(cf);
    c.mergeBlockCharFormat(cf);
    c.endEditBlock();
    m_edit->mergeCurrentCharFormat(cf);
    emit stateChanged();
}

void WordDocument::insertTable(int rows, int cols)
{
    QTextTableFormat tf;
    tf.setBorder(1);
    tf.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
    tf.setBorderBrush(QColor("#808080"));
    tf.setCellPadding(5);
    tf.setCellSpacing(0);
    tf.setBorderCollapse(true);
    tf.setWidth(QTextLength(QTextLength::PercentageLength, 100));
    m_edit->textCursor().insertTable(rows, cols, tf);
}

void WordDocument::tableOp(int op)
{
    QTextCursor c = m_edit->textCursor();
    QTextTable *t = c.currentTable();
    if (!t) { emit message(tr("Place the cursor inside a table first."), Toast::Info); return; }
    const QTextTableCell cell = t->cellAt(c);
    switch (op) {
    case 0: t->insertRows(cell.row(), 1); break;
    case 1: t->insertRows(cell.row() + 1, 1); break;
    case 2: t->insertColumns(cell.column(), 1); break;
    case 3: t->insertColumns(cell.column() + 1, 1); break;
    case 4: if (t->rows() > 1) t->removeRows(cell.row(), 1); break;
    case 5: if (t->columns() > 1) t->removeColumns(cell.column(), 1); break;
    case 6: t->mergeCells(c); break;
    }
}

void WordDocument::insertImage()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Insert picture"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp)"));
    if (path.isEmpty()) return;
    const QImage img(path);
    if (img.isNull()) { emit message(tr("That image could not be read."), Toast::Error); return; }
    insertPicture(img); // leaves the new picture selected, with its resize handles showing
}

void WordDocument::insertLink()
{
    bool ok = false;
    const QString url = QInputDialog::getText(this, tr("Insert link"), tr("Address (URL):"), QLineEdit::Normal, QStringLiteral("https://"), &ok);
    if (!ok || url.trimmed().isEmpty()) return;
    QTextCharFormat f;
    f.setAnchor(true);
    f.setAnchorHref(url.trimmed());
    f.setForeground(QColor("#0563C1"));
    f.setFontUnderline(true);
    QTextCursor c = m_edit->textCursor();
    if (c.hasSelection()) c.mergeCharFormat(f); else c.insertText(url.trimmed(), f);
}

void WordDocument::removeLink()
{
    QTextCharFormat f;
    f.setAnchor(false);
    f.setAnchorHref(QString());
    f.setFontUnderline(false);
    f.setForeground(QColor("#1B1E27"));
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) c.select(QTextCursor::WordUnderCursor);
    c.mergeCharFormat(f);
}

void WordDocument::insertPageBreak()
{
    QTextBlockFormat bf;
    bf.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
    m_edit->textCursor().insertBlock(bf);
}

bool WordDocument::eventFilter(QObject *o, QEvent *e)
{
    if (o == m_edit && e->type() == QEvent::KeyPress && !m_edit->isReadOnly()) {
        auto *ke = static_cast<QKeyEvent *>(e);
        const bool enter = ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter;
        if (enter && (ke->modifiers() & Qt::ControlModifier)) {
            insertPageBreak();
            return true;
        }
        if (enter && !(ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
            // A new paragraph must not inherit "start on a new page" from the paragraph it is split from.
            QTextCursor c = m_edit->textCursor();
            QTextBlockFormat bf = c.blockFormat();
            if (bf.pageBreakPolicy().testFlag(QTextFormat::PageBreak_AlwaysBefore)) {
                bf.setPageBreakPolicy(QTextFormat::PageBreak_Auto);
                c.insertBlock(bf);
                m_edit->setTextCursor(c);
                return true;
            }
        }
    }
    if (o == m_edit->viewport() && e->type() == QEvent::MouseButtonDblClick && !m_viewMode) {
        auto *me = static_cast<QMouseEvent *>(e);
        if (me->button() == Qt::LeftButton && selectImageAt(me->position())) {
            emit pictureActivated(); // opens the Picture tab
            return true;
        }
    }
    if (o == m_edit->viewport() && e->type() == QEvent::MouseButtonPress && !m_viewMode) {
        auto *me = static_cast<QMouseEvent *>(e);
        if (me->button() == Qt::LeftButton || me->button() == Qt::RightButton) { // a click on a picture selects it, so the picture tools know which one to change
            QTextDocument *doc = m_edit->document();
            const int hit = doc->documentLayout()->hitTest(me->position(), Qt::ExactHit);
            if (hit >= 0 && hit < doc->characterCount() - 1 && doc->characterAt(hit) == QChar::ObjectReplacementCharacter) {
                QTextCursor c(doc);
                c.setPosition(hit);
                c.setPosition(hit + 1, QTextCursor::KeepAnchor);
                if (c.charFormat().isImageFormat()) {
                    m_edit->setTextCursor(c);
                    m_edit->setFocus();
                    return true;
                }
            }
        }
    }
    if (o == m_edit->viewport() && e->type() == QEvent::MouseButtonRelease) {
        auto *me = static_cast<QMouseEvent *>(e);
        if (me->button() == Qt::LeftButton && (m_viewMode || (me->modifiers() & Qt::ControlModifier))) {
            const QString a = m_edit->anchorAt(me->pos());
            if (!a.isEmpty()) QDesktopServices::openUrl(QUrl(a));
        }
    }
    return DocumentView::eventFilter(o, e);
}

// ------------------------------------------------------------------ extra editing commands
void WordDocument::setVerticalAlign(int mode)
{
    QTextCharFormat cf;
    cf.setVerticalAlignment(mode == 1 ? QTextCharFormat::AlignSuperScript : mode == 2 ? QTextCharFormat::AlignSubScript : QTextCharFormat::AlignNormal);
    m_edit->mergeCurrentCharFormat(cf);
}

void WordDocument::setCapitalization(QFont::Capitalization c)
{
    QTextCharFormat cf;
    cf.setFontCapitalization(c);
    m_edit->mergeCurrentCharFormat(cf);
}

void WordDocument::insertDateTime()
{
    m_edit->textCursor().insertText(QLocale().toString(QDateTime::currentDateTime(), QStringLiteral("d MMMM yyyy, h:mm")));
}

void WordDocument::insertHorizontalRule() { m_edit->textCursor().insertHtml(QStringLiteral("<hr>")); }

void WordDocument::pastePlainText()
{
    const QString text = QApplication::clipboard()->text();
    if (!text.isEmpty()) m_edit->textCursor().insertText(text); // formatting of the clipboard is discarded
}

void WordDocument::setTypewriter(bool on)
{
    if (m_view)
        m_view->setTypewriter(on);
}

void WordDocument::formatPainter()
{
    if (!m_hasPainter) {
        m_painterFormat = m_edit->currentCharFormat();
        m_hasPainter = true;
        emit message(tr("Format copied. Select text and click Format Painter again to apply it."), Toast::Info);
        return;
    }
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) c.select(QTextCursor::WordUnderCursor);
    c.mergeCharFormat(m_painterFormat);
    m_hasPainter = false;
}

bool WordDocument::typewriter() const { return m_view->typewriter(); }

void WordDocument::copyAsMarkdown()
{
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) c.select(QTextCursor::Document); // no selection: copy the whole document
    QTextDocument tmp;
    QTextCursor tc(&tmp);
    tc.insertFragment(QTextDocumentFragment(c));
    QApplication::clipboard()->setText(tmp.toMarkdown());
    emit message(tr("Copied as Markdown."), Toast::Success);
}

void WordDocument::insertSymbol(const QString &symbol) { m_edit->textCursor().insertText(symbol); }

void WordDocument::setParagraphShading(const QColor &color, bool clear)
{
    QTextBlockFormat bf;
    bf.setBackground(clear ? QBrush(Qt::NoBrush) : QBrush(color));
    QTextCursor c = m_edit->textCursor();
    c.mergeBlockFormat(bf);
}

void WordDocument::setCellShading(const QColor &color, bool clear)
{
    QTextCursor c = m_edit->textCursor();
    QTextTable *table = c.currentTable();
    if (!table) { emit message(tr("Place the cursor inside a table first."), Toast::Info); return; }
    auto shade = [&](QTextTableCell cell) {
        QTextTableCellFormat cf = cell.format().toTableCellFormat();
        cf.setBackground(clear ? QBrush(Qt::NoBrush) : QBrush(color));
        cell.setFormat(cf);
    };
    int firstRow, numRows, firstCol, numCols;
    if (c.hasSelection()) {
        c.selectedTableCells(&firstRow, &numRows, &firstCol, &numCols);

        // Keep the remaining existing code here
        for (int r = firstRow; r < firstRow + numRows; ++r)
            for (int col = firstCol; col < firstCol + numCols; ++col) shade(table->cellAt(r, col));
    } else {
        shade(table->cellAt(c));
    }
}

// Custom, themed right-click menu (replaces Qt's default menu).
void WordDocument::showContextMenu()
{
    {
        QTextImageFormat pf;
        const QTextCursor cur = m_edit->textCursor();
        if (!m_viewMode && cur.hasSelection() && cur.selectionEnd() - cur.selectionStart() == 1 && findImage(nullptr, &pf)) {
            emit pictureMenuRequested(QCursor::pos()); // pictures get their own menu
            return;
        }
    }
    QMenu menu(this);
    MenuStyle::apply(&menu);
    const QTextCursor c = m_edit->textCursor();
    const bool ro = m_viewMode, sel = c.hasSelection();
    const FormatState st = formatState();
    auto add = [&](QMenu *m, const QString &icon, const QString &text, bool enabled, const std::function<void()> &fn, bool checkable = false, bool checked = false) {
        QAction *a = m->addAction(MenuStyle::icon(icon), text);
        a->setEnabled(enabled);
        a->setCheckable(checkable);
        a->setChecked(checked);
        connect(a, &QAction::triggered, this, [fn] { fn(); });
        return a;
    };
    add(&menu, QStringLiteral("cut"), tr("Cut\tCtrl+X"), !ro && sel, [this] { m_edit->cut(); });
    add(&menu, QStringLiteral("copy"), tr("Copy\tCtrl+C"), sel, [this] { m_edit->copy(); });
    add(&menu, QStringLiteral("paste"), tr("Paste\tCtrl+V"), !ro, [this] { m_edit->paste(); });
    add(&menu, QStringLiteral("paste-text"), tr("Paste as plain text"), !ro, [this] { pastePlainText(); });
    add(&menu, QStringLiteral("code"), tr("Copy as Markdown"), true, [this] { copyAsMarkdown(); });
    menu.addSeparator();
    add(&menu, QStringLiteral("bold"), tr("Bold\tCtrl+B"), !ro, [this, st] { setBold(!st.bold); }, true, st.bold);
    add(&menu, QStringLiteral("italic"), tr("Italic\tCtrl+I"), !ro, [this, st] { setItalic(!st.italic); }, true, st.italic);
    add(&menu, QStringLiteral("underline"), tr("Underline\tCtrl+U"), !ro, [this, st] { setUnderline(!st.underline); }, true, st.underline);
    add(&menu, QStringLiteral("clear-format"), tr("Clear formatting"), !ro, [this] { clearFormatting(); });
    menu.addSeparator();
    add(&menu, QStringLiteral("link"), tr("Insert link…\tCtrl+K"), !ro, [this] { insertLink(); });
    if (m_edit->currentCharFormat().isAnchor()) add(&menu, QStringLiteral("unlink"), tr("Remove link"), !ro, [this] { removeLink(); });

    if (st.inTable) {
        QMenu *table = menu.addMenu(MenuStyle::icon(QStringLiteral("table")), tr("Table"));
        MenuStyle::apply(table);
        const struct { const char *t, *i; int op; } ops[] = { { "Insert row above", "row-above", 0 }, { "Insert row below", "row-below", 1 }, { "Insert column left", "col-left", 2 },
            { "Insert column right", "col-right", 3 }, { "Delete row", "row-delete", 4 }, { "Delete column", "col-delete", 5 }, { "Merge cells", "merge-cells", 6 } };
        for (const auto &o : ops) add(table, QLatin1String(o.i), tr(o.t), !ro, [this, op = o.op] { tableOp(op); });
    }
    QMenu *insert = menu.addMenu(MenuStyle::icon(QStringLiteral("plus")), tr("Insert"));
    MenuStyle::apply(insert);
    add(insert, QStringLiteral("image"), tr("Picture…"), !ro, [this] { insertImage(); });
    add(insert, QStringLiteral("page-break"), tr("Page break"), !ro, [this] { insertPageBreak(); });
    add(insert, QStringLiteral("clock"), tr("Date and time"), !ro, [this] { insertDateTime(); });
    add(insert, QStringLiteral("hr"), tr("Horizontal line"), !ro, [this] { insertHorizontalRule(); });
    menu.addSeparator();
    if (sel && c.selectedText().size() < 120) {
        const QString q = c.selectedText().simplified();
        add(&menu, QStringLiteral("find"), tr("Search the web for “%1”").arg(q.left(24) + (q.size() > 24 ? QStringLiteral("…") : QString())), true,
            [q] { QDesktopServices::openUrl(QUrl(QStringLiteral("https://duckduckgo.com/?q=") + QString::fromUtf8(QUrl::toPercentEncoding(q)))); });
    }
    add(&menu, QStringLiteral("find"), tr("Find and replace…\tCtrl+H"), true, [this] { m_find->open(true); });
    add(&menu, QStringLiteral("align-justify"), tr("Select all\tCtrl+A"), true, [this] { m_edit->selectAll(); });
    menu.exec(QCursor::pos()); // QCursor::pos() because the editor lives inside a graphics proxy
}

void WordDocument::setShowMarks(bool on)
{
    m_showMarks = on;
    QTextDocument *doc = m_edit->document();
    QTextOption opt = doc->defaultTextOption();
    const QTextOption::Flags marks = QTextOption::ShowTabsAndSpaces | QTextOption::ShowLineAndParagraphSeparators;
    opt.setFlags(on ? (opt.flags() | marks) : (opt.flags() & ~marks));
    doc->setDefaultTextOption(opt);
}

void WordDocument::insertTableOfContents()
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();

    auto headings = [doc]() {
        QList<QPair<int, QString>> list;
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
            const int level = b.blockFormat().headingLevel();
            const QString text = b.text().trimmed();
            if (level >= 1 && level <= 3 && !text.isEmpty()) list.append({ level, text });
        }
        return list;
    };
    auto pageNumbers = [this, doc]() {
        QList<int> pages;
        const qreal step = qMax<qreal>(1.0, m_view->pageStep());
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
            const int level = b.blockFormat().headingLevel();
            if (level >= 1 && level <= 3 && !b.text().trimmed().isEmpty())
                pages.append(1 + int(doc->documentLayout()->blockBoundingRect(b).top() / step));
        }
        return pages;
    };

    const auto heads = headings();
    if (heads.isEmpty()) {
        emit message(tr("Add headings (Heading 1-3) first, then insert the table of contents."), Toast::Info);
        return;
    }
    const qreal textWidth = doc->pageSize().width() - 2 * doc->documentMargin();

    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    if (c.hasSelection()) c.removeSelectedText();
    if (!c.atBlockStart()) c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    const int firstBlock = c.blockNumber();
    QTextBlockFormat titleBf;
    titleBf.setBottomMargin(8);
    QTextCharFormat titleCf;
    titleCf.setFontPointSize(16);
    titleCf.setFontWeight(QFont::Bold);
    c.setBlockFormat(titleBf);
    c.setCharFormat(titleCf);
    c.insertText(tr("Table of Contents"));
    for (const auto &h : heads) {
        QTextBlockFormat bf;
        bf.setLeftMargin((h.first - 1) * 18);
        bf.setBottomMargin(3);
        QTextOption::Tab tab;
        tab.position = textWidth;
        tab.type = QTextOption::RightTab;
        bf.setTabPositions({ tab });
        c.insertBlock(bf, QTextCharFormat());
        c.insertText(h.second + QLatin1Char('\t') + QLatin1Char('0'));
    }
    c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    c.endEditBlock();
    m_edit->setTextCursor(c);

    // Second pass: now that the contents take up room, fill in the real page numbers (merged into the same undo step).
    const QList<int> pages = pageNumbers();
    QTextCursor fix(doc);
    fix.joinPreviousEditBlock();
    QTextBlock b = doc->findBlockByNumber(firstBlock + 1);
    for (int i = 0; i < heads.size() && b.isValid(); ++i, b = b.next()) {
        const QString line = b.text();
        const int tabAt = line.lastIndexOf(QLatin1Char('\t'));
        if (tabAt < 0 || i >= pages.size()) continue;
        QTextCursor n(b);
        n.setPosition(b.position() + tabAt + 1);
        n.setPosition(b.position() + line.size(), QTextCursor::KeepAnchor);
        n.insertText(QString::number(pages[i]));
    }
    fix.endEditBlock();
}

void WordDocument::sortParagraphs(bool ascending)
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) {
        emit message(tr("Select the paragraphs you want to sort."), Toast::Info);
        return;
    }
    QTextDocument *doc = m_edit->document();
    QTextBlock first = doc->findBlock(c.selectionStart());
    QTextBlock last = doc->findBlock(c.selectionEnd());
    if (last != first && last.position() == c.selectionEnd()) last = last.previous(); // selection ended at the start of the next paragraph
    if (!first.isValid() || !last.isValid() || first == last) return;

    QStringList lines;
    for (QTextBlock b = first;; b = b.next()) {
        lines << b.text();
        if (b == last) break;
    }
    std::sort(lines.begin(), lines.end(), [ascending](const QString &a, const QString &b) {
        const int r = a.localeAwareCompare(b);
        return ascending ? r < 0 : r > 0;
    });
    QTextCursor edit(doc);
    edit.setPosition(first.position());
    edit.setPosition(last.position() + last.length() - 1, QTextCursor::KeepAnchor);
    edit.insertText(lines.join(QLatin1Char('\n')));
}

void WordDocument::editHeaderFooter(bool header)
{
    if (m_edit->isReadOnly()) return;
    PageSetup ps = pageSetup();
    bool ok = false;
    const QString text = QInputDialog::getText(this, header ? tr("Header") : tr("Footer"),
                                               tr("Text shown on every page.\nUse {page} for the page number and {pages} for the page count.\nLeave empty to remove it."),
                                               QLineEdit::Normal, header ? ps.headerText : ps.footerText, &ok);
    if (!ok) return;
    (header ? ps.headerText : ps.footerText) = text.trimmed();
    setPageSetup(ps);
    m_edit->document()->setModified(true);
}

void WordDocument::applyColumns(int n)
{
    if (m_edit->isReadOnly()) return;
    constexpr int kColumnsProp = QTextFormat::UserProperty + 11; // marks the tables made by this command
    QTextDocument *doc = m_edit->document();
    QTextCursor c = m_edit->textCursor();

    if (n <= 1) { // back to ordinary paragraphs
        QTextTable *t = c.currentTable();
        if (!t || !t->format().property(kColumnsProp).toBool()) {
            emit message(tr("Place the cursor inside a column layout first."), Toast::Info);
            return;
        }
        QStringList paras;
        for (int r = 0; r < t->rows(); ++r)
            for (int col = 0; col < t->columns(); ++col) {
                QTextCursor cc = t->cellAt(r, col).firstCursorPosition();
                cc.setPosition(t->cellAt(r, col).lastCursorPosition().position(), QTextCursor::KeepAnchor);
                const QString text = cc.selection().toPlainText();
                if (!text.isEmpty()) paras << text;
            }
        QTextCursor del(doc);
        del.setPosition(t->firstPosition() - 1);
        del.setPosition(t->lastPosition() + 1, QTextCursor::KeepAnchor);
        del.beginEditBlock();
        del.removeSelectedText();
        del.insertText(paras.join(QLatin1Char('\n')));
        del.endEditBlock();
        return;
    }

    if (c.currentTable()) {
        emit message(tr("Columns cannot be placed inside a table."), Toast::Info);
        return;
    }
    QStringList paras;
    if (c.hasSelection()) {
        paras = c.selection().toPlainText().split(QLatin1Char('\n'));
        while (!paras.isEmpty() && paras.last().isEmpty()) paras.removeLast();
    }
    QTextTableFormat tf;
    tf.setBorder(0);
    tf.setCellPadding(10);
    tf.setCellSpacing(0);
    tf.setWidth(QTextLength(QTextLength::PercentageLength, 100));
    tf.setColumnWidthConstraints(QList<QTextLength>(n, QTextLength(QTextLength::PercentageLength, 100.0 / n)));
    tf.setProperty(kColumnsProp, true);

    c.beginEditBlock();
    if (c.hasSelection()) c.removeSelectedText();
    QTextTable *t = c.insertTable(1, n, tf);
    if (!paras.isEmpty()) { // share the selected paragraphs evenly between the columns
        const int per = (int(paras.size()) + n - 1) / n;
        for (int col = 0; col < n; ++col) {
            const QStringList part = paras.mid(col * per, per);
            if (!part.isEmpty()) t->cellAt(0, col).firstCursorPosition().insertText(part.join(QLatin1Char('\n')));
        }
    }
    c.endEditBlock();
    m_edit->setTextCursor(t->cellAt(0, 0).firstCursorPosition());
}

void WordDocument::setTextDirection(bool rtl)
{
    if (m_edit->isReadOnly()) return;
    QTextBlockFormat bf;
    bf.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
    bf.setAlignment(rtl ? Qt::AlignRight : Qt::AlignLeft);
    QTextCursor c = m_edit->textCursor();
    c.mergeBlockFormat(bf);
}

void WordDocument::setFirstLineIndent(int mode)
{
    if (m_edit->isReadOnly()) return;
    constexpr qreal kIndent = 47.0; // about 1.25 cm
    QTextBlockFormat bf;
    if (mode == 1) {
        bf.setTextIndent(kIndent);
    } else if (mode == 2) {
        bf.setLeftMargin(kIndent);
        bf.setTextIndent(-kIndent);
    } else {
        bf.setTextIndent(0);
    }
    QTextCursor c = m_edit->textCursor();
    c.mergeBlockFormat(bf);
}

void WordDocument::insertEndnote()
{
    if (m_edit->isReadOnly()) return;
    bool ok = false;
    const QString note = QInputDialog::getText(this, tr("Insert endnote"), tr("Note text:"), QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || note.isEmpty()) return;

    QTextDocument *doc = m_edit->document();
    static const QRegularExpression numbered(QStringLiteral("^\\d+\\.\\s"));
    const QString title = QStringLiteral("Endnotes");
    int count = 0;
    bool haveTitle = false;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (b.text() == title) {
            haveTitle = true;
            count = 0;
        } else if (haveTitle && numbered.match(b.text()).hasMatch()) {
            ++count;
        }
    }

    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    QTextCharFormat sup;
    sup.setVerticalAlignment(QTextCharFormat::AlignSuperScript);
    c.insertText(QString::number(count + 1), sup);
    QTextCharFormat normal;
    normal.setVerticalAlignment(QTextCharFormat::AlignNormal);
    c.mergeCharFormat(normal); // text typed after the marker is not superscript

    auto append = [doc](const QTextBlockFormat &bf, const QTextCharFormat &cf, const QString &text) {
        QTextCursor e(doc);
        e.movePosition(QTextCursor::End);
        if (e.block().text().isEmpty()) e.setBlockFormat(bf);
        else e.insertBlock(bf, cf);
        e.insertText(text, cf);
    };
    if (!haveTitle) {
        QTextBlockFormat tb;
        tb.setTopMargin(24);
        QTextCharFormat tc;
        tc.setFontWeight(QFont::Bold);
        tc.setFontPointSize(12);
        append(tb, tc, title);
    }
    QTextCharFormat nc;
    nc.setFontPointSize(10);
    append(QTextBlockFormat(), nc, QStringLiteral("%1.  %2").arg(count + 1).arg(note));
    c.endEditBlock();
    m_edit->setTextCursor(c);
}

QList<WordDocument::Heading> WordDocument::headings() const
{
    QList<Heading> out;
    for (QTextBlock b = m_edit->document()->begin(); b.isValid(); b = b.next()) {
        const int level = b.blockFormat().headingLevel();
        const QString text = b.text().trimmed();
        if (level >= 1 && level <= 3 && !text.isEmpty()) out.append({ level, text, b.blockNumber() });
    }
    return out;
}

void WordDocument::goToBlock(int block)
{
    const QTextBlock b = m_edit->document()->findBlockByNumber(block);
    if (!b.isValid()) return;
    m_edit->setTextCursor(QTextCursor(b));
    m_view->ensureCursorVisible();
    m_edit->setFocus();
}

void WordDocument::stepFontSize(int dir)
{
    if (m_edit->isReadOnly()) return;
    static const qreal sizes[] = { 8, 9, 10, 10.5, 11, 12, 14, 16, 18, 20, 24, 28, 32, 36, 48, 72 };
    constexpr int kCount = 16;
    qreal cur = m_edit->currentCharFormat().fontPointSize();
    if (cur <= 0) cur = m_edit->font().pointSizeF();
    if (cur <= 0) cur = 11;
    qreal next = cur;
    if (dir > 0) {
        for (int i = 0; i < kCount; ++i)
            if (sizes[i] > cur + 0.01) { next = sizes[i]; break; }
    } else {
        for (int i = kCount - 1; i >= 0; --i)
            if (sizes[i] < cur - 0.01) { next = sizes[i]; break; }
    }
    setFontSize(next);
    emit stateChanged();
}

void WordDocument::setUnderlineStyle(QTextCharFormat::UnderlineStyle style)
{
    if (m_edit->isReadOnly()) return;
    QTextCharFormat cf;
    cf.setUnderlineStyle(style);
    m_edit->mergeCurrentCharFormat(cf);
    emit stateChanged();
}

void WordDocument::setLetterSpacing(qreal px)
{
    if (m_edit->isReadOnly()) return;
    QTextCharFormat cf;
    cf.setFontLetterSpacingType(QFont::AbsoluteSpacing);
    cf.setFontLetterSpacing(px);
    m_edit->mergeCurrentCharFormat(cf);
}

void WordDocument::cleanUpText(int what)
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();
    const QTextCursor sel = m_edit->textCursor();
    int from = 0, to = doc->characterCount() - 1; // the selection, or the whole document
    if (sel.hasSelection()) {
        from = sel.selectionStart();
        to = sel.selectionEnd();
    }
    int changes = 0;
    QTextCursor edit(doc);
    edit.beginEditBlock();
    if (what == 0 || what == 1) {
        const QRegularExpression re(what == 0 ? QStringLiteral(" {2,}") : QStringLiteral("[ \\t]+$"));
        int pos = from;
        while (true) {
            QTextCursor found = doc->find(re, pos);
            if (found.isNull() || found.selectionEnd() > to) break;
            const int start = found.selectionStart();
            const int len = found.selectionEnd() - start;
            if (what == 0) found.insertText(QStringLiteral(" "));
            else found.removeSelectedText();
            const int kept = what == 0 ? 1 : 0;
            to += kept - len;
            pos = start + kept;
            ++changes;
        }
    } else if (what == 2) {
        QList<int> empty;
        for (QTextBlock b = doc->findBlock(from); b.isValid() && b.position() <= to; b = b.next())
            if (b.text().isEmpty() && b.next().isValid() && b.blockFormat().pageBreakPolicy() == QTextFormat::PageBreak_Auto
                && !QTextCursor(b).currentTable() && !b.textList())
                empty.append(b.position());
        for (int i = int(empty.size()) - 1; i >= 0; --i) {
            QTextCursor d(doc);
            d.setPosition(empty[i]);
            d.deleteChar();
            ++changes;
        }
    } else {
        QList<int> ends;
        for (QTextBlock b = doc->findBlock(from); b.isValid() && b.next().isValid() && b.position() + b.length() - 1 < to; b = b.next())
            if (!b.text().isEmpty() && !b.next().text().isEmpty() && !QTextCursor(b).currentTable())
                ends.append(b.position() + b.length() - 1);
        for (int i = int(ends.size()) - 1; i >= 0; --i) {
            QTextCursor d(doc);
            d.setPosition(ends[i]);
            d.deleteChar();
            d.insertText(QStringLiteral(" "));
            ++changes;
        }
    }
    edit.endEditBlock();
    emit message(changes ? tr("Cleaned up %n place(s).", "", changes) : tr("Nothing to clean up."), changes ? Toast::Success : Toast::Info);
}

void WordDocument::textToTable()
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) {
        emit message(tr("Select the lines you want to turn into a table. Separate the cells with tabs, semicolons or commas."), Toast::Info);
        return;
    }
    QStringList lines = c.selection().toPlainText().split(QLatin1Char('\n'));
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty()) lines.removeLast();
    if (lines.isEmpty()) return;
    auto occurrences = [&lines](QChar s) {
        int n = 0;
        for (const QString &l : lines) n += l.count(s);
        return n;
    };
    QChar sep = QLatin1Char('\t');
    if (occurrences(sep) == 0) sep = occurrences(QLatin1Char(';')) > 0 ? QLatin1Char(';') : QLatin1Char(',');
    QList<QStringList> rows;
    int cols = 1;
    for (const QString &l : lines) {
        QStringList fields = l.split(sep);
        for (QString &f : fields) f = f.trimmed();
        cols = qMax(cols, int(fields.size()));
        rows.append(fields);
    }
    QTextTableFormat tf;
    tf.setBorder(1);
    tf.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
    tf.setBorderBrush(QColor("#808080"));
    tf.setCellPadding(5);
    tf.setCellSpacing(0);
    tf.setBorderCollapse(true);
    tf.setWidth(QTextLength(QTextLength::PercentageLength, 100));
    c.beginEditBlock();
    c.removeSelectedText();
    QTextTable *t = c.insertTable(int(rows.size()), cols, tf);
    for (int r = 0; r < rows.size(); ++r)
        for (int col = 0; col < rows[r].size(); ++col)
            if (!rows[r][col].isEmpty()) t->cellAt(r, col).firstCursorPosition().insertText(rows[r][col]);
    c.endEditBlock();
}

void WordDocument::tableToText()
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c = m_edit->textCursor();
    QTextTable *t = c.currentTable();
    if (!t) {
        emit message(tr("Place the cursor inside a table first."), Toast::Info);
        return;
    }
    QStringList lines;
    for (int r = 0; r < t->rows(); ++r) {
        QStringList cells;
        for (int col = 0; col < t->columns(); ++col) {
            QTextCursor cc = t->cellAt(r, col).firstCursorPosition();
            cc.setPosition(t->cellAt(r, col).lastCursorPosition().position(), QTextCursor::KeepAnchor);
            QString text = cc.selection().toPlainText();
            cells << text.replace(QLatin1Char('\n'), QLatin1Char(' '));
        }
        lines << cells.join(QLatin1Char('\t'));
    }
    QTextCursor del(m_edit->document());
    del.setPosition(t->firstPosition() - 1);
    del.setPosition(t->lastPosition() + 1, QTextCursor::KeepAnchor);
    del.beginEditBlock();
    del.removeSelectedText();
    del.insertText(lines.join(QLatin1Char('\n')));
    del.endEditBlock();
}

void WordDocument::insertSampleText(int paragraphs)
{
    if (m_edit->isReadOnly()) return;
    static const char *lorem[] = {
        "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Integer nec odio. Praesent libero. Sed cursus ante dapibus diam. Sed nisi. Nulla quis sem at nibh elementum imperdiet.",
        "Duis sagittis ipsum. Praesent mauris. Fusce nec tellus sed augue semper porta. Mauris massa. Vestibulum lacinia arcu eget nulla. Class aptent taciti sociosqu ad litora torquent per conubia nostra.",
        "Curabitur sodales ligula in libero. Sed dignissim lacinia nunc. Curabitur tortor. Pellentesque nibh. Aenean quam. In scelerisque sem at dolor. Maecenas mattis. Sed convallis tristique sem."
    };
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    for (int i = 0; i < qBound(1, paragraphs, 3); ++i) {
        if (i > 0) c.insertBlock();
        c.insertText(QString::fromLatin1(lorem[i]));
    }
    c.endEditBlock();
}

void WordDocument::insertCoverPage(const QString &title, const QString &subtitle, const QString &author, const QString &date, int style)
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c(m_edit->document());
    c.setPosition(0);
    const QTextBlockFormat origBf = c.blockFormat();
    const QColor accent = style == 1 ? QColor("#1F9D6B") : style == 2 ? QColor("#1B1E27") : QColor("#2F4FD8");
    const Qt::Alignment align = style == 1 ? Qt::AlignLeft : Qt::AlignHCenter;
    auto format = [&](qreal pt, bool bold, const QColor &color, qreal top, qreal bottom) {
        QTextBlockFormat bf;
        bf.setAlignment(align);
        bf.setTopMargin(top);
        bf.setBottomMargin(bottom);
        QTextCharFormat cf;
        cf.setFontPointSize(pt);
        cf.setFontWeight(bold ? QFont::Bold : QFont::Normal);
        cf.setForeground(color);
        return qMakePair(bf, cf);
    };
    c.beginEditBlock();
    auto t = format(style == 1 ? 40 : 34, true, accent, 180, 8);
    c.setBlockFormat(t.first);
    c.insertText(title, t.second);
    if (!subtitle.isEmpty()) {
        auto s = format(16, false, QColor("#5B6478"), 0, 40);
        c.insertBlock(s.first, s.second);
        c.insertText(subtitle, s.second);
    }
    if (!author.isEmpty()) {
        auto a = format(13, true, QColor("#1B1E27"), subtitle.isEmpty() ? 40 : 120, 2);
        c.insertBlock(a.first, a.second);
        c.insertText(author, a.second);
    }
    if (!date.isEmpty()) {
        auto d = format(12, false, QColor("#5B6478"), author.isEmpty() ? 40 : 0, 0);
        c.insertBlock(d.first, d.second);
        c.insertText(date, d.second);
    }
    QTextBlockFormat rest = origBf; // the old first paragraph starts on page two
    rest.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
    c.insertBlock(rest, QTextCharFormat());
    c.endEditBlock();
}

void WordDocument::insertBlankPage()
{
    insertPageBreak();
    insertPageBreak();
}

void WordDocument::insertTextBox()
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c = m_edit->textCursor();
    if (c.currentTable()) {
        emit message(tr("A text box cannot be placed inside a table."), Toast::Info);
        return;
    }
    QTextTableFormat tf;
    tf.setBorder(1.5);
    tf.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
    tf.setBorderBrush(QColor("#4F6BED"));
    tf.setCellPadding(12);
    tf.setCellSpacing(0);
    tf.setWidth(QTextLength(QTextLength::PercentageLength, 60));
    tf.setAlignment(Qt::AlignHCenter);
    c.beginEditBlock();
    QTextTable *t = c.insertTable(1, 1, tf);
    QTextTableCellFormat cell;
    cell.setBackground(QColor("#F5F7FF"));
    t->cellAt(0, 0).setFormat(cell);
    t->cellAt(0, 0).firstCursorPosition().insertText(tr("Type your text here"));
    c.endEditBlock();
    QTextCursor sel = t->cellAt(0, 0).firstCursorPosition();
    sel.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    m_edit->setTextCursor(sel);
}

void WordDocument::insertSignatureLine(const QString &name, const QString &role)
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    QTextBlockFormat first;
    first.setTopMargin(28);
    c.insertBlock(first, QTextCharFormat());
    c.insertText(QStringLiteral("X  ____________________________________"));
    QTextBlockFormat tight;
    tight.setTopMargin(2);
    QTextCharFormat bold;
    bold.setFontWeight(QFont::Bold);
    c.insertBlock(tight, bold);
    c.insertText(name.isEmpty() ? tr("Signer name") : name, bold);
    if (!role.isEmpty()) {
        QTextCharFormat small;
        small.setFontPointSize(9);
        small.setForeground(QColor("#5B6478"));
        c.insertBlock(tight, small);
        c.insertText(role, small);
    }
    c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    c.endEditBlock();
    m_edit->setTextCursor(c);
}

void WordDocument::insertScientificNotation()
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    QTextCharFormat normal;
    normal.setVerticalAlignment(QTextCharFormat::AlignNormal);
    QTextCharFormat sup;
    sup.setVerticalAlignment(QTextCharFormat::AlignSuperScript);
    c.insertText(QString::fromUtf8("× 10"), normal);
    c.insertText(QStringLiteral("n"), sup);
    c.mergeCharFormat(normal);
    c.endEditBlock();
    m_edit->setTextCursor(c);
}

void WordDocument::insertCaption(const QString &label, const QString &text, bool above)
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();
    const QRegularExpression numbered(QStringLiteral("^%1 (\\d+)").arg(QRegularExpression::escape(label)));
    int highest = 0;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QRegularExpressionMatch m = numbered.match(b.text());
        if (m.hasMatch()) highest = qMax(highest, m.captured(1).toInt());
    }
    QString caption = QStringLiteral("%1 %2").arg(label).arg(highest + 1);
    if (!text.trimmed().isEmpty()) caption += QStringLiteral(": ") + text.trimmed();

    QTextBlockFormat bf;
    bf.setAlignment(Qt::AlignHCenter);
    bf.setTopMargin(4);
    bf.setBottomMargin(10);
    QTextCharFormat cf;
    cf.setFontPointSize(10);
    cf.setFontItalic(true);
    cf.setForeground(QColor("#44546A"));

    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    if (above) {
        const QTextBlockFormat origBf = c.blockFormat();
        const QTextCharFormat origCf = c.charFormat();
        c.movePosition(QTextCursor::StartOfBlock);
        c.setBlockFormat(bf);
        c.insertText(caption, cf);
        c.insertBlock(origBf, origCf);
    } else {
        c.movePosition(QTextCursor::EndOfBlock);
        c.insertBlock(bf, cf);
        c.insertText(caption, cf);
    }
    c.endEditBlock();
}

bool WordDocument::updateTableOfContents()
{
    if (m_edit->isReadOnly()) return false;
    QTextDocument *doc = m_edit->document();
    const QString title = tr("Table of Contents");
    QTextBlock start;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (b.text() == title) { start = b; break; }
    if (!start.isValid()) {
        emit message(tr("There is no table of contents yet. Insert one first."), Toast::Info);
        return false;
    }
    int endPos = start.position() + start.length() - 1;
    for (QTextBlock b = start.next(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        if (text.isEmpty() || !text.contains(QLatin1Char('\t')) || !text.at(text.size() - 1).isDigit()) break;
        endPos = b.position() + b.length() - 1;
    }
    QTextCursor del(doc);
    del.beginEditBlock();
    del.setPosition(start.position());
    del.setPosition(endPos, QTextCursor::KeepAnchor);
    del.removeSelectedText();
    m_edit->setTextCursor(del);
    insertTableOfContents();
    del.endEditBlock();
    return true;
}

QStringList WordDocument::bookmarks() const
{
    QStringList names;
    for (QTextBlock b = m_edit->document()->begin(); b.isValid(); b = b.next())
        for (QTextBlock::iterator it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat cf = it.fragment().charFormat();
            if (cf.isAnchor() && cf.anchorHref().isEmpty()) // an anchor without a target address is a bookmark
                for (const QString &n : cf.anchorNames())
                    if (!names.contains(n) && !n.startsWith(QLatin1String("index:"))) names << n; // "index:" anchors belong to the index
        }
    names.sort(Qt::CaseInsensitive);
    return names;
}

bool WordDocument::addBookmark(const QString &name)
{
    if (m_edit->isReadOnly() || name.trimmed().isEmpty()) return false;
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) c.select(QTextCursor::WordUnderCursor);
    if (!c.hasSelection()) {
        emit message(tr("Select some text first, then add the bookmark."), Toast::Info);
        return false;
    }
    QTextCharFormat cf;
    cf.setAnchor(true);
    cf.setAnchorNames({ name.trimmed() });
    c.mergeCharFormat(cf);
    return true;
}

bool WordDocument::goToBookmark(const QString &name)
{
    for (QTextBlock b = m_edit->document()->begin(); b.isValid(); b = b.next())
        for (QTextBlock::iterator it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat cf = it.fragment().charFormat();
            if (cf.isAnchor() && cf.anchorNames().contains(name)) {
                QTextCursor c(m_edit->document());
                c.setPosition(it.fragment().position());
                c.setPosition(it.fragment().position() + it.fragment().length(), QTextCursor::KeepAnchor);
                m_edit->setTextCursor(c);
                m_view->ensureCursorVisible();
                m_edit->setFocus();
                return true;
            }
        }
    return false;
}

void WordDocument::deleteBookmark(const QString &name)
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();
    QTextCursor edit(doc);
    edit.beginEditBlock();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        for (QTextBlock::iterator it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat cf = it.fragment().charFormat();
            if (cf.isAnchor() && cf.anchorHref().isEmpty() && cf.anchorNames().contains(name)) {
                QTextCursor c(doc);
                c.setPosition(it.fragment().position());
                c.setPosition(it.fragment().position() + it.fragment().length(), QTextCursor::KeepAnchor);
                QTextCharFormat none;
                none.setAnchor(false);
                none.setAnchorNames(QStringList());
                c.mergeCharFormat(none);
            }
        }
    edit.endEditBlock();
}

void WordDocument::setDocumentFont(const QString &family)
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();
    QFont f = doc->defaultFont();
    f.setFamily(family);
    doc->setDefaultFont(f);
    QTextCursor c(doc);
    c.select(QTextCursor::Document);
    QTextCharFormat cf;
    cf.setFontFamilies({ family });
    c.beginEditBlock();
    c.mergeCharFormat(cf);
    c.endEditBlock();
    emit stateChanged();
}

void WordDocument::applySpacingPreset(int preset)
{
    if (m_edit->isReadOnly()) return;
    const qreal after = preset == 0 ? 6 : preset == 1 ? 0 : preset == 2 ? 12 : 18;
    const qreal line = preset == 1 ? 100 : preset == 2 ? 115 : preset == 3 ? 150 : 108;
    QTextDocument *doc = m_edit->document();
    QTextCursor edit(doc);
    edit.beginEditBlock();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        QTextBlockFormat bf;
        bf.setTopMargin(0);
        bf.setBottomMargin(after);
        bf.setLineHeight(line, QTextBlockFormat::ProportionalHeight);
        QTextCursor bc(b);
        bc.mergeBlockFormat(bf);
    }
    edit.endEditBlock();
}

void WordDocument::selectAllText()
{
    m_edit->selectAll();
    m_edit->setFocus();
}

void WordDocument::markAsFinal()
{
    setViewMode(true);
    emit message(tr("Marked as final. Editing is turned off; choose Editing in the Editing menu to change it again."), Toast::Info);
}

bool WordDocument::findImage(QTextCursor *where, QTextImageFormat *fmt) const
{
    QTextDocument *doc = m_edit->document();
    const QTextCursor cur = m_edit->textCursor();
    auto tryAt = [&](int start) {
        if (start < 0 || start >= doc->characterCount() - 1) return false;
        if (doc->characterAt(start) != QChar::ObjectReplacementCharacter) return false;
        QTextCursor c(doc);
        c.setPosition(start);
        c.setPosition(start + 1, QTextCursor::KeepAnchor);
        const QTextCharFormat cf = c.charFormat();
        if (!cf.isImageFormat()) return false;
        if (where) *where = c;
        if (fmt) *fmt = cf.toImageFormat();
        return true;
    };
    if (cur.hasSelection()) return tryAt(cur.selectionStart());
    return tryAt(cur.position()) || tryAt(cur.position() - 1);
}

QImage WordDocument::imageData(const QTextImageFormat &fmt) const
{
    const QVariant v = m_edit->document()->resource(QTextDocument::ImageResource, QUrl(fmt.name()));
    QImage img = v.value<QImage>();
    if (img.isNull()) img = v.value<QPixmap>().toImage();
    if (img.isNull()) img = QImage(fmt.name());
    return img;
}

bool WordDocument::replaceImage(const QImage &img, ImageScale mode)
{
    QTextCursor c;
    QTextImageFormat f;
    if (m_edit->isReadOnly() || img.isNull() || !findImage(&c, &f)) return false;
    const QImage old = imageData(f);
    const QString name = QStringLiteral("myword-image-") + QUuid::createUuid().toString(QUuid::Id128);
    m_edit->document()->addResource(QTextDocument::ImageResource, QUrl(name), img);
    QTextImageFormat nf = f;
    nf.setName(name);
    const qreal oldW = f.width() > 0 ? f.width() : qreal(old.width());
    qreal w = oldW;
    if (mode == ScalePixels && old.width() > 0) w = img.width() * (oldW / old.width()); // keep the same on-page scale
    nf.setWidth(w);
    nf.setHeight(w * img.height() / qMax(1, img.width()));
    c.setCharFormat(nf);
    m_edit->setTextCursor(c); // keep the picture selected
    return true;
}

QSizeF WordDocument::imageDisplaySize() const
{
    QTextImageFormat f;
    if (!findImage(nullptr, &f)) return QSizeF();
    const QImage img = imageData(f);
    return QSizeF(f.width() > 0 ? f.width() : img.width(), f.height() > 0 ? f.height() : img.height());
}

void WordDocument::setImageDisplaySize(qreal width, qreal height, bool joinUndo)
{
    QTextCursor c;
    QTextImageFormat f;
    if (m_edit->isReadOnly() || !findImage(&c, &f)) return;
    f.setWidth(width);
    f.setHeight(height);
    if (joinUndo) c.joinPreviousEditBlock();
    else c.beginEditBlock();
    c.setCharFormat(f);
    c.endEditBlock();
    m_edit->setTextCursor(c);
}

bool WordDocument::selectImageAt(const QPointF &viewportPos)
{
    QTextDocument *doc = m_edit->document();
    const int hit = doc->documentLayout()->hitTest(viewportPos, Qt::ExactHit);
    if (hit < 0 || hit >= doc->characterCount() - 1 || doc->characterAt(hit) != QChar::ObjectReplacementCharacter) return false;
    QTextCursor c(doc);
    c.setPosition(hit);
    c.setPosition(hit + 1, QTextCursor::KeepAnchor);
    if (!c.charFormat().isImageFormat()) return false;
    m_edit->setTextCursor(c);
    m_edit->setFocus();
    return true;
}

void WordDocument::updateImageHandles()
{
    auto *handles = static_cast<ImageHandles *>(m_handles);
    if (!handles) return;
    QTextCursor c;
    QTextImageFormat f;
    const QTextCursor cur = m_edit->textCursor();
    if (m_viewMode || !cur.hasSelection() || cur.selectionEnd() - cur.selectionStart() != 1 || !findImage(&c, &f)) {
        handles->hide();
        return;
    }
    QTextDocument *doc = m_edit->document();
    const int pos = c.selectionStart();
    const QTextBlock b = doc->findBlock(pos);
    QTextLayout *lay = b.layout();
    if (!lay || lay->lineCount() == 0) {
        handles->hide();
        return;
    }
    const QTextLine line = lay->lineForTextPosition(pos - b.position());
    if (!line.isValid()) {
        handles->hide();
        return;
    }
    const QSizeF size = imageDisplaySize();
    const QPointF origin = doc->documentLayout()->blockBoundingRect(b).topLeft();
    const qreal x = origin.x() + line.cursorToX(pos - b.position());
    const qreal y = origin.y() + line.y() + line.ascent() - size.height(); // pictures sit on the text baseline
    handles->track(QRectF(QPointF(x, y), size), m_view->zoom());
}

void WordDocument::applyHeadingColors(const QColor &h1, const QColor &h2, const QColor &h3)
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();
    QTextCursor edit(doc);
    edit.beginEditBlock();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const int level = b.blockFormat().headingLevel();
        if (level < 1 || level > 3 || b.text().isEmpty()) continue;
        QTextCursor c(b);
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        QTextCharFormat cf;
        cf.setForeground(level == 1 ? h1 : level == 2 ? h2 : h3);
        c.mergeCharFormat(cf);
    }
    edit.endEditBlock();
}

void WordDocument::setImageAlignment(Qt::Alignment alignment)
{
    QTextCursor c;
    if (m_edit->isReadOnly() || !findImage(&c, nullptr)) return;
    QTextBlockFormat bf;
    bf.setAlignment(alignment);
    c.mergeBlockFormat(bf);
}

QString WordDocument::imageAltText() const
{
    QTextImageFormat f;
    if (!findImage(nullptr, &f)) return QString();
    return f.stringProperty(QTextFormat::UserProperty + 41);
}

void WordDocument::setImageAltText(const QString &alt)
{
    QTextCursor c;
    QTextImageFormat f;
    if (m_edit->isReadOnly() || !findImage(&c, &f)) return;
    f.setProperty(QTextFormat::UserProperty + 41, alt);
    f.setToolTip(alt);
    c.setCharFormat(f);
    m_edit->setTextCursor(c);
}

void WordDocument::insertPicture(const QImage &img)
{
    if (m_edit->isReadOnly() || img.isNull()) return;
    const QString name = QStringLiteral("myword-image-") + QUuid::createUuid().toString(QUuid::Id128);
    m_edit->document()->addResource(QTextDocument::ImageResource, QUrl(name), img);
    const qreal maxW = pageSetup().contentSizePx().width();
    const qreal w = qMin<qreal>(img.width(), maxW);
    QTextImageFormat f;
    f.setName(name);
    f.setWidth(w);
    f.setHeight(w * img.height() / qMax(1, img.width()));
    QTextCursor c = m_edit->textCursor();
    c.insertImage(f);
    c.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor); // leave the new picture selected
    m_edit->setTextCursor(c);
}

void WordDocument::printViaPdf()
{
    const QString path = QDir::temp().filePath(QStringLiteral("MyOpenSpace-print-") + QUuid::createUuid().toString(QUuid::Id128).left(8) + QStringLiteral(".pdf"));
    QString err;
    if (!PdfExport::write(m_edit->document(), pageSetup(), path, &err)) {
        emit message(err.isEmpty() ? tr("The document could not be prepared for printing.") : err, Toast::Error);
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    emit message(tr("Opened a print-ready PDF in your PDF viewer. Use its Print button."), Toast::Info);
}

// ------------------------------------------------------------------ comments

QList<WordDocument::Comment> WordDocument::comments() const
{
    QList<Comment> out;
    for (QTextBlock b = m_edit->document()->begin(); b.isValid(); b = b.next())
        for (QTextBlock::iterator it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fr = it.fragment();
            const QTextCharFormat cf = fr.charFormat();
            const QString text = cf.stringProperty(QTextFormat::UserProperty + 31);
            if (text.isEmpty()) continue;
            const QString author = cf.stringProperty(QTextFormat::UserProperty + 32);
            if (!out.isEmpty() && out.last().text == text && out.last().author == author && out.last().position + out.last().length == fr.position()) {
                out.last().length += fr.length(); // the same comment continues across a formatting change
                out.last().snippet += fr.text();
            } else {
                out.append({ author, text, fr.text(), fr.position(), fr.length() });
            }
        }
    return out;
}

bool WordDocument::addComment(const QString &author, const QString &text)
{
    if (m_edit->isReadOnly() || text.trimmed().isEmpty()) return false;
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) c.select(QTextCursor::WordUnderCursor);
    if (!c.hasSelection()) {
        emit message(tr("Select the text the comment is about first."), Toast::Info);
        return false;
    }
    QTextCharFormat cf;
    cf.setBackground(QColor("#FFF1A8"));
    cf.setProperty(QTextFormat::UserProperty + 31, text.trimmed());
    cf.setProperty(QTextFormat::UserProperty + 32, author);
    cf.setToolTip(author.isEmpty() ? text.trimmed() : author + QStringLiteral(": ") + text.trimmed());
    c.mergeCharFormat(cf);
    return true;
}

void WordDocument::deleteComment(int position)
{
    if (m_edit->isReadOnly()) return;
    for (const Comment &cm : comments())
        if (position >= cm.position && position <= cm.position + cm.length) {
            QTextCursor c(m_edit->document());
            c.setPosition(cm.position);
            c.setPosition(cm.position + cm.length, QTextCursor::KeepAnchor);
            QTextCharFormat none;
            none.setBackground(QBrush(Qt::NoBrush));
            none.setProperty(QTextFormat::UserProperty + 31, QString());
            none.setProperty(QTextFormat::UserProperty + 32, QString());
            none.setToolTip(QString());
            c.mergeCharFormat(none);
            return;
        }
}

bool WordDocument::goToComment(int position)
{
    for (const Comment &cm : comments())
        if (cm.position == position) {
            QTextCursor c(m_edit->document());
            c.setPosition(cm.position);
            c.setPosition(cm.position + cm.length, QTextCursor::KeepAnchor);
            m_edit->setTextCursor(c);
            m_view->ensureCursorVisible();
            m_edit->setFocus();
            return true;
        }
    return false;
}

bool WordDocument::stepComment(bool forward)
{
    const QList<Comment> all = comments();
    if (all.isEmpty()) return false;
    const QTextCursor cur = m_edit->textCursor();
    const int pos = forward ? cur.selectionEnd() : cur.selectionStart();
    const Comment *target = nullptr;
    if (forward) {
        for (const Comment &c : all) if (c.position >= pos) { target = &c; break; }
        if (!target) target = &all.first();
    } else {
        for (int i = int(all.size()) - 1; i >= 0; --i) if (all[i].position < pos) { target = &all[i]; break; }
        if (!target) target = &all.last();
    }
    return goToComment(target->position);
}

// ------------------------------------------------------------------ text helpers

void WordDocument::applyDropCap()
{
    if (m_edit->isReadOnly()) return;
    QTextCursor c = m_edit->textCursor();
    c.movePosition(QTextCursor::StartOfBlock);
    if (c.atBlockEnd()) {
        emit message(tr("Put the cursor in a paragraph with text first."), Toast::Info);
        return;
    }
    c.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    qreal base = c.charFormat().fontPointSize();
    if (base <= 0) base = 11;
    QTextCharFormat cf;
    cf.setFontPointSize(base * 3);
    cf.setFontWeight(QFont::Bold);
    cf.setForeground(QColor("#2F4FD8"));
    c.mergeCharFormat(cf);
    emit message(tr("The first letter is now large. Text does not wrap around it yet."), Toast::Info);
}

void WordDocument::toggleTextOutline()
{
    if (m_edit->isReadOnly()) return;
    const bool on = m_edit->currentCharFormat().textOutline().style() != Qt::NoPen;
    QTextCharFormat cf;
    cf.setTextOutline(on ? QPen(Qt::NoPen) : QPen(QColor("#2F4FD8"), 0.9));
    m_edit->mergeCurrentCharFormat(cf);
}

void WordDocument::insertParagraphs(const QStringList &lines, bool hanging, const QString &heading)
{
    if (m_edit->isReadOnly() || lines.isEmpty()) return;
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    if (!c.atBlockStart()) c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    if (!heading.isEmpty()) {
        QTextBlockFormat hb;
        hb.setBottomMargin(8);
        QTextCharFormat hc;
        hc.setFontPointSize(16);
        hc.setFontWeight(QFont::Bold);
        c.setBlockFormat(hb);
        c.setCharFormat(hc);
        c.insertText(heading);
        c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    }
    for (int i = 0; i < lines.size(); ++i) {
        QTextBlockFormat bf;
        if (hanging) {
            bf.setLeftMargin(36);
            bf.setTextIndent(-36);
        }
        bf.setBottomMargin(6);
        c.setBlockFormat(bf);
        c.setCharFormat(QTextCharFormat());
        c.insertText(lines[i]);
        if (i + 1 < lines.size()) c.insertBlock(bf, QTextCharFormat());
    }
    c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    c.endEditBlock();
    m_edit->setTextCursor(c);
}

void WordDocument::insertTableOfFigures(const QString &label)
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();
    const QRegularExpression numbered(QStringLiteral("^%1 \\d+").arg(QRegularExpression::escape(label)));
    auto pageOf = [this, doc](const QTextBlock &b) {
        return 1 + int(doc->documentLayout()->blockBoundingRect(b).top() / qMax<qreal>(1.0, m_view->pageStep()));
    };
    QStringList texts;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (numbered.match(b.text()).hasMatch()) texts << b.text();
    if (texts.isEmpty()) {
        emit message(tr("There are no \"%1\" captions yet. Add some with References → Insert caption.").arg(label), Toast::Info);
        return;
    }
    const qreal textWidth = doc->pageSize().width() - 2 * doc->documentMargin();
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    if (c.hasSelection()) c.removeSelectedText();
    if (!c.atBlockStart()) c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    const int firstBlock = c.blockNumber();
    QTextBlockFormat titleBf;
    titleBf.setBottomMargin(8);
    QTextCharFormat titleCf;
    titleCf.setFontPointSize(16);
    titleCf.setFontWeight(QFont::Bold);
    c.setBlockFormat(titleBf);
    c.setCharFormat(titleCf);
    c.insertText(tr("Table of %1s").arg(label));
    for (const QString &t : std::as_const(texts)) {
        QTextBlockFormat bf;
        bf.setBottomMargin(3);
        QTextOption::Tab tab;
        tab.position = textWidth;
        tab.type = QTextOption::RightTab;
        bf.setTabPositions({ tab });
        c.insertBlock(bf, QTextCharFormat());
        c.insertText(t + QStringLiteral("\t0"));
    }
    c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    c.endEditBlock();
    m_edit->setTextCursor(c);

    QList<int> pages; // now that the list takes room, read the real page numbers
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (numbered.match(b.text()).hasMatch() && !b.text().contains(QLatin1Char('\t'))) pages << pageOf(b);
    QTextCursor fix(doc);
    fix.joinPreviousEditBlock();
    QTextBlock b = doc->findBlockByNumber(firstBlock + 1);
    for (int i = 0; i < texts.size() && b.isValid(); ++i, b = b.next()) {
        const QString line = b.text();
        const int tabAt = line.lastIndexOf(QLatin1Char('\t'));
        if (tabAt < 0 || i >= pages.size()) continue;
        QTextCursor n(b);
        n.setPosition(b.position() + tabAt + 1);
        n.setPosition(b.position() + line.size(), QTextCursor::KeepAnchor);
        n.insertText(QString::number(pages[i]));
    }
    fix.endEditBlock();
}

void WordDocument::markIndexEntry(const QString &term)
{
    if (m_edit->isReadOnly() || term.trimmed().isEmpty()) return;
    QTextCursor c = m_edit->textCursor();
    if (!c.hasSelection()) c.select(QTextCursor::WordUnderCursor);
    if (!c.hasSelection()) return;
    QTextCharFormat cf;
    cf.setAnchor(true);
    cf.setAnchorNames({ QStringLiteral("index:") + term.trimmed() });
    c.mergeCharFormat(cf);
}

void WordDocument::insertIndex()
{
    if (m_edit->isReadOnly()) return;
    QTextDocument *doc = m_edit->document();
    QMap<QString, QList<int>> entries;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const int page = 1 + int(doc->documentLayout()->blockBoundingRect(b).top() / qMax<qreal>(1.0, m_view->pageStep()));
        for (QTextBlock::iterator it = b.begin(); !it.atEnd(); ++it)
            for (const QString &n : it.fragment().charFormat().anchorNames())
                if (n.startsWith(QLatin1String("index:"))) {
                    QList<int> &pages = entries[n.mid(6)];
                    if (!pages.contains(page)) pages << page;
                }
    }
    if (entries.isEmpty()) {
        emit message(tr("No index entries yet. Select a word and use References → Mark entry."), Toast::Info);
        return;
    }
    const qreal textWidth = doc->pageSize().width() - 2 * doc->documentMargin();
    QTextCursor c = m_edit->textCursor();
    c.beginEditBlock();
    if (!c.atBlockStart()) c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    QTextBlockFormat titleBf;
    titleBf.setBottomMargin(8);
    QTextCharFormat titleCf;
    titleCf.setFontPointSize(16);
    titleCf.setFontWeight(QFont::Bold);
    c.setBlockFormat(titleBf);
    c.setCharFormat(titleCf);
    c.insertText(tr("Index"));
    QStringList terms = entries.keys();
    std::sort(terms.begin(), terms.end(), [](const QString &a, const QString &b) { return a.localeAwareCompare(b) < 0; });
    for (const QString &term : std::as_const(terms)) {
        QList<int> pages = entries.value(term);
        std::sort(pages.begin(), pages.end());
        QStringList numbers;
        for (int p : std::as_const(pages)) numbers << QString::number(p);
        QTextBlockFormat bf;
        bf.setBottomMargin(2);
        QTextOption::Tab tab;
        tab.position = textWidth;
        tab.type = QTextOption::RightTab;
        bf.setTabPositions({ tab });
        c.insertBlock(bf, QTextCharFormat());
        c.insertText(term + QLatin1Char('\t') + numbers.join(QStringLiteral(", ")));
    }
    c.insertBlock(QTextBlockFormat(), QTextCharFormat());
    c.endEditBlock();
    m_edit->setTextCursor(c);
}

QStringList WordDocument::accessibilityIssues() const
{
    QStringList issues;
    QTextDocument *doc = m_edit->document();
    int missingAlt = 0, images = 0, headings = 0, emptyHeadings = 0;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const int level = b.blockFormat().headingLevel();
        if (level > 0) {
            ++headings;
            if (b.text().trimmed().isEmpty()) ++emptyHeadings;
        }
        for (QTextBlock::iterator it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat cf = it.fragment().charFormat();
            if (!cf.isImageFormat()) continue;
            ++images;
            if (cf.stringProperty(QTextFormat::UserProperty + 41).trimmed().isEmpty()) ++missingAlt;
        }
    }
    if (missingAlt > 0) issues << tr("%n picture(s) have no alt text. Select a picture and use Picture → Alt text.", "", missingAlt);
    if (emptyHeadings > 0) issues << tr("%n heading(s) are empty.", "", emptyHeadings);
    if (headings == 0 && stats().words > 300) issues << tr("The document is long but has no headings. Headings help people move around.");
    if (images == 0 && missingAlt == 0 && headings > 0 && emptyHeadings == 0) return QStringList();
    return issues;
}
