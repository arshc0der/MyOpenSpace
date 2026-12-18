#pragma once
#include <QHash>
#include <QKeySequence>
#include <functional>
#include <initializer_list>

#include "myword/editor/pictureui.h"
#include "ui/workspace/workspace.h"

class ColorMenu;
class IconButton;
class QComboBox;
class StyleGallery;
class FontPicker;
class QLabel;
class QSlider;
class RibbonButton;
class RibbonGroup;
class RibbonPage;
class WordDocument;

// MyWord ribbon (File, Home, Insert, Layout, Review, View), status bar and document factory.
class WordWorkspace : public Workspace
{
    Q_OBJECT
public:
    explicit WordWorkspace(QWidget *parent = nullptr);
    WordDocument *wordDoc() const;

protected:
    DocumentView *createBlankDocument() override;
    void syncState() override;
    void syncStatus() override;

private:
    void buildFile();
    void buildHome();
    void buildInsert();
    void buildLayout();
    void buildReview();
    void buildView();
    void buildStatusBar();

    // ---- feature tabs and "under development" buttons (wordfeatures.cpp)
    struct SoonItem { const char *title; const char *icon; const char *details; };
    void registerFeatures();   // connects ribbon buttons to the features that already work (wordtools.cpp)
    QHash<QString, std::function<void()>> m_featureHandlers;
    QStringList m_mergeHeaders;
    QList<QStringList> m_mergeRows;
    void commentDialog();
    void commentsPaneDialog();
    void quickPartsDialog();
    void shapesDialog();
    void iconsDialog();
    void wordArtDialog();
    void chartDialog();
    void takeScreenshot(bool clip);
    void sourcesDialog();
    void citationDialog();
    void bibliographyAction();
    void figuresDialog();
    void indexMarkDialog();
    void editorCheckDialog();
    void accessibilityDialog();
    void compareDialog();
    void mergeLoadCsv();
    void mergeTypeList();
    void mergeInsertField();
    void mergeAddressBlock();
    void mergeGreeting();
    void mergePreview();
    void mergeCheck();
    void mergeFinish(bool print);
    QMenu *m_pictureMenu = nullptr;   // right-click menu of a selected picture
    int m_pictureTab = 3;             // position of the Picture tab in the ribbon
    void hookPictureSignals(WordDocument *d);
    void readAloud();
    void themesDialog();
    void colorsDialog();
    void buildPicture();
    void runPictureTool(const QString &title, const QString &icon, const QList<PictureUi::SliderSpec> &sliders, const PictureUi::Op &op,
                        bool keepDisplaySize = false, QColor *color = nullptr);
    void noPictureDialog();
    void resizePictureDialog();
    void altTextDialog();
    void buildDesign();
    void buildReferences();
    void buildMailings();
    void buildDeveloper();
    void buildCopilot();
    void extendFile(RibbonPage *page);
    void extendHome(RibbonPage *page);
    void extendInsert(RibbonPage *page);
    void extendLayout(RibbonPage *page);
    void extendReview(RibbonPage *page);
    void extendView(RibbonPage *page);
    QAction *soon(const QString &title, const QString &icon, const QString &details = QString(), const QKeySequence &shortcut = QKeySequence());
    QMenu *soonMenu(std::initializer_list<SoonItem> items);
    void addSoonGroup(RibbonPage *page, const QString &title, std::initializer_list<SoonItem> items, int largeCount = 0);
    void coverPageDialog();
    void signatureDialog();
    void bookmarkDialog();
    void captionDialog();
    void watermarkDialog();
    void pageBorderDialog();
    void propertiesDialog();
    void translateSelection();
    QAction *editAction(const QString &text, const QString &icon, const QKeySequence &sc = {}, bool checkable = false);
    void showWordCount();
    void insertTableDialog();

    QAction *m_bold, *m_italic, *m_underline, *m_strike, *m_bullets, *m_numbers;
    QAction *m_alignL, *m_alignC, *m_alignR, *m_alignJ, *m_undo, *m_redo, *m_cut, *m_copy, *m_pageNumbers, *m_viewMode, *m_rulerAct, *m_typewriterAct;
    int m_goal = 0; // word-count goal, 0 = none (stored in settings)
    FontPicker *m_fontBox;
    QComboBox *m_sizeBox;
    StyleGallery *m_styleBox;
    QAction *m_marksAct;
    RibbonButton *m_colorBtn, *m_highlightBtn;
    QColor m_textColor = QColor("#C00000"), m_highlightColor = QColor("#FFFF00");
    QLabel *m_pageLabel, *m_wordsLabel, *m_modeLabel, *m_zoomLabel;
    QSlider *m_zoomSlider;
};
