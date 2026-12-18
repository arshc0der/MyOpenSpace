#pragma once
#include <QTextBlock>
#include <QTextListFormat>
#include <QTimer>
#include <functional>

#include "myword/document/pagesetup.h"
#include "ui/workspace/workspace.h"

class FindBar;
class Ruler;
class PageView;
class QTextEdit;

// One MyWord document: page canvas + find bar, with all editing commands the ribbon drives.
class WordDocument : public DocumentView
{
    Q_OBJECT
public:
    struct FormatState {
        bool bold = false, italic = false, underline = false, strike = false;
        QString family;
        qreal size = 11;
        Qt::Alignment align = Qt::AlignLeft;
        int listStyle = 0, heading = 0;
        bool inTable = false, hasSelection = false, canUndo = false, canRedo = false;
    };
    struct Stats { int words = 0, chars = 0, charsNoSpaces = 0, paragraphs = 0, pages = 1, page = 1; };

    explicit WordDocument(QWidget *parent = nullptr);
    ~WordDocument() override;

    // DocumentView
    QString displayName() const override;
    QString filePath() const override { return m_path; }
    bool isModified() const override;
    bool save() override;
    bool saveAs() override;
    bool isViewMode() const override { return m_viewMode; }
    void setViewMode(bool on) override;
    void load(const QString &path, bool viewMode) override;
    void aboutToClose() override;
    void activated() override;

    void loadRecovery(const QByteArray &html, const QString &id);
    bool exportTo(const QString &path);
    void exportDialog(const QString &suffix);

    QTextEdit *edit() const { return m_edit; }
    PageView *view() const { return m_view; }
    FindBar *findBar() const { return m_find; }
    void setRulerVisible(bool on);
    bool rulerVisible() const;
    FormatState formatState() const;
    Stats stats() const;
    PageSetup pageSetup() const;
    void setPageSetup(const PageSetup &ps);

    // Character formatting
    void setFontFamily(const QString &family);
    void setFontSize(qreal pt);
    void setBold(bool on);
    void setItalic(bool on);
    void setUnderline(bool on);
    void setStrike(bool on);
    void setTextColor(const QColor &c);
    void setHighlight(const QColor &c, bool clear = false);
    void clearFormatting();
    // Paragraph formatting
    void setAlignment(Qt::Alignment a);
    void toggleList(QTextListFormat::Style style);
    void changeIndent(int delta);
    void setLineSpacing(qreal percent);
    void setParagraphSpacing(qreal beforePt, qreal afterPt);
    void applyStyle(int index); // 0 Normal, 1 Title, 2-4 Heading 1-3, 5 Quote
    // Insert
    void insertTable(int rows, int cols);
    void insertImage();
    void insertLink();
    void removeLink();
    void setVerticalAlign(int mode);                  // 0 normal, 1 superscript, 2 subscript
    void setCapitalization(QFont::Capitalization c);
    void insertDateTime();
    void insertTableOfContents(); // from Heading 1-3 paragraphs, with page numbers
    void sortParagraphs(bool ascending);
    void editHeaderFooter(bool header);   // text shown at the top / bottom of every page
    void applyColumns(int columns);       // 2-3 text columns (a borderless table); 1 turns it back into paragraphs
    void setTextDirection(bool rtl);
    void setFirstLineIndent(int mode);    // 0 none, 1 first line, 2 hanging
    void insertEndnote();
    struct Heading { int level; QString text; int block; };
    QList<Heading> headings() const;      // Heading 1-3 paragraphs, for the navigation menu
    void goToBlock(int block);
    void stepFontSize(int direction);                       // +1 grow / -1 shrink through the usual sizes
    void setUnderlineStyle(QTextCharFormat::UnderlineStyle style);
    void setLetterSpacing(qreal px);                        // character spacing: negative = tighter
    void cleanUpText(int what);                             // 0 extra spaces, 1 trailing spaces, 2 empty paragraphs, 3 join lines
    void textToTable();
    void tableToText();
    void insertSampleText(int paragraphs);
    // --- pages and objects
    void insertCoverPage(const QString &title, const QString &subtitle, const QString &author, const QString &date, int style);
    void insertBlankPage();
    void insertTextBox();
    void insertSignatureLine(const QString &name, const QString &role);
    void insertScientificNotation();            // "x 10" followed by a superscript exponent
    void insertCaption(const QString &label, const QString &text, bool above);
    bool updateTableOfContents();               // rebuilds an existing table of contents from the headings
    // --- bookmarks (named anchors on text)
    QStringList bookmarks() const;
    bool addBookmark(const QString &name);
    bool goToBookmark(const QString &name);
    void deleteBookmark(const QString &name);
    // --- whole-document formatting
    void setDocumentFont(const QString &family);
    void applySpacingPreset(int preset);        // 0 default, 1 compact, 2 relaxed, 3 open
    void selectAllText();
    void markAsFinal();
    // --- pictures: the tools work on the picture that is selected (or right next to the cursor)
    enum ImageScale { ScalePixels, KeepDisplaySize };
    bool findImage(QTextCursor *where, QTextImageFormat *fmt) const;
    QImage imageData(const QTextImageFormat &fmt) const;
    bool replaceImage(const QImage &img, ImageScale mode);
    QSizeF imageDisplaySize() const;
    void setImageDisplaySize(qreal width, qreal height, bool joinUndo = false); // joinUndo: continue the previous edit (dragging a handle)
    bool selectImageAt(const QPointF &viewportPos);
    void setImageAlignment(Qt::Alignment alignment);
    QString imageAltText() const;
    void setImageAltText(const QString &alt);
    void insertPicture(const QImage &img);      // a picture made by the app: shapes, icons, charts, screenshots ...
    void printViaPdf();
    // --- comments: a highlighted passage that carries a note (shown as a tooltip)
    struct Comment { QString author, text, snippet; int position = 0, length = 0; };
    QList<Comment> comments() const;
    bool addComment(const QString &author, const QString &text);
    void deleteComment(int position);
    bool goToComment(int position);
    bool stepComment(bool forward);
    // --- text and paragraph helpers
    void applyHeadingColors(const QColor &h1, const QColor &h2, const QColor &h3);
    void applyDropCap();                         // makes the first letter of the paragraph large
    void toggleTextOutline();
    void insertParagraphs(const QStringList &lines, bool hanging, const QString &heading = QString());
    void insertTableOfFigures(const QString &label);
    void markIndexEntry(const QString &term);
    void insertIndex();
    QStringList accessibilityIssues() const;                         // prepares a print-ready PDF and opens it in the system PDF viewer
    void insertHorizontalRule();
    void pastePlainText();
    void formatPainter();
    void copyAsMarkdown();
    void insertSymbol(const QString &symbol);
    void setParagraphShading(const QColor &c, bool clear = false);
    void setCellShading(const QColor &c, bool clear = false);
    void setTypewriter(bool on);
    bool typewriter() const;
    void setShowMarks(bool on);   // paragraph marks, spaces and tabs
    bool showMarks() const { return m_showMarks; }
    void showContextMenu();                              // 1st call copies the format, 2nd call applies it
    void insertPageBreak();
    void tableOp(int op); // 0 row above,1 row below,2 col left,3 col right,4 del row,5 del col,6 merge
    void setPageNumbers(bool on);

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

signals:
    void pictureMenuRequested(const QPoint &globalPos); // right click on a selected picture
    void pictureActivated();                             // double click on a picture

private:
    void updateImageHandles();
    QWidget *m_handles = nullptr;  // the resize handles drawn over a selected picture
    bool m_resizing = false;
    bool writeFile(const QString &path, QString *error);
    bool saveToPath(const QString &path);
    bool parseBytes(const QString &path, const QByteArray &data, QString *error);
    void applyViewMode();
    void blocksInSelection(const std::function<void(const QTextBlock &)> &fn) const;

    QString m_path, m_untitled, m_id;
    bool m_viewMode = false;
    PageView *m_view;
    QTextEdit *m_edit;
    FindBar *m_find;
    Ruler *m_ruler;
    QTimer m_statsTimer;
    QTextCharFormat m_painterFormat;
    bool m_hasPainter = false;
    bool m_showMarks = false;
};
