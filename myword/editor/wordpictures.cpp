// MyWord: the Picture tab. Click a picture in the document, then use these tools to crop, resize, rotate, recolour and style it.
#include "wordworkspace.h"

#include <QTextCursor>
#include <QTextDocumentFragment>
#include <QTextEdit>

#include <QCheckBox>
#include <QLabel>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSpinBox>

#include "myword/document/pictureops.h"
#include "myword/document/worddocument.h"
#include "ui/dialogs/themeddialog.h"
#include "ui/ribbon/ribbon.h"

using PictureUi::SliderSpec;

void WordWorkspace::noPictureDialog()
{
    ThemedDialog dlg(window(), tr("Select a picture"), tr("The picture tools change the picture you have selected."), QStringLiteral("image"));
    auto *body = new QLabel(tr("Click a picture in your document, then choose a tool again. To add a picture, use Insert → Picture."), &dlg);
    body->setWordWrap(true);
    dlg.content()->addWidget(body);
    dlg.addCloseButton(tr("OK"));
    dlg.exec();
}

void WordWorkspace::runPictureTool(const QString &title, const QString &icon, const QList<SliderSpec> &sliders, const PictureUi::Op &op, bool keepDisplaySize,
                                   QColor *color)
{
    auto *d = wordDoc();
    if (!d) return;
    QTextImageFormat f;
    if (!d->findImage(nullptr, &f)) {
        noPictureDialog();
        return;
    }
    const QImage src = d->imageData(f);
    if (src.isNull()) {
        noPictureDialog();
        return;
    }
    QImage out;
    if (sliders.isEmpty() && !color) out = op(src, QList<int>(), 1.0);
    else if (!PictureUi::adjust(window(), title, tr("The preview updates as you change the settings."), icon, src, sliders, op, &out, color)) return;
    d->replaceImage(out, keepDisplaySize ? WordDocument::KeepDisplaySize : WordDocument::ScalePixels);
}

void WordWorkspace::resizePictureDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    QTextImageFormat f;
    if (!d->findImage(nullptr, &f)) {
        noPictureDialog();
        return;
    }
    const QImage img = d->imageData(f);
    const QSizeF size = d->imageDisplaySize();
    if (img.isNull() || size.isEmpty()) return;
    const double ratio = size.width() / qMax(1.0, size.height());

    ThemedDialog dlg(window(), tr("Resize picture"), tr("Original size: %1 × %2 pixels").arg(img.width()).arg(img.height()), QStringLiteral("image"));
    auto *w = new QSpinBox(&dlg);
    w->setRange(10, 8000);
    w->setSuffix(tr(" px"));
    w->setValue(qRound(size.width()));
    auto *h = new QSpinBox(&dlg);
    h->setRange(10, 8000);
    h->setSuffix(tr(" px"));
    h->setValue(qRound(size.height()));
    auto *pct = new QSpinBox(&dlg);
    pct->setRange(5, 800);
    pct->setSuffix(QStringLiteral(" %"));
    pct->setValue(qRound(100.0 * size.width() / img.width()));
    auto *lock = new QCheckBox(tr("Keep the proportions"), &dlg);
    lock->setChecked(true);
    bool busy = false;
    connect(w, &QSpinBox::valueChanged, &dlg, [&](int v) {
        if (busy) return;
        busy = true;
        if (lock->isChecked()) h->setValue(qRound(v / ratio));
        pct->setValue(qRound(100.0 * v / img.width()));
        busy = false;
    });
    connect(h, &QSpinBox::valueChanged, &dlg, [&](int v) {
        if (busy) return;
        busy = true;
        if (lock->isChecked()) w->setValue(qRound(v * ratio));
        pct->setValue(qRound(100.0 * w->value() / img.width()));
        busy = false;
    });
    connect(pct, &QSpinBox::valueChanged, &dlg, [&](int v) {
        if (busy) return;
        busy = true;
        w->setValue(qRound(img.width() * v / 100.0));
        h->setValue(qRound(w->value() / ratio));
        busy = false;
    });
    dlg.form()->addRow(tr("Width"), w);
    dlg.form()->addRow(tr("Height"), h);
    dlg.form()->addRow(tr("Scale"), pct);
    dlg.form()->addRow(QString(), lock);
    dlg.addButton(tr("Original size"), [&] { pct->setValue(100); });
    dlg.addOkCancel(tr("Apply"));
    if (dlg.exec() == QDialog::Accepted) d->setImageDisplaySize(w->value(), h->value());
}

void WordWorkspace::altTextDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    QTextImageFormat f;
    if (!d->findImage(nullptr, &f)) {
        noPictureDialog();
        return;
    }
    ThemedDialog dlg(window(), tr("Alt text"), tr("Describe the picture for people who cannot see it. Screen readers read this out loud."), QStringLiteral("accessibility"));
    auto *text = new QPlainTextEdit(d->imageAltText(), &dlg);
    text->setPlaceholderText(tr("For example: A bar chart showing sales growing every month"));
    text->setFixedHeight(90);
    dlg.content()->addWidget(text);
    dlg.addOkCancel(tr("Save"));
    if (dlg.exec() == QDialog::Accepted) d->setImageAltText(text->toPlainText().trimmed());
}

void WordWorkspace::buildPicture()
{
    RibbonPage *page = m_ribbon->addPage(tr("Picture"));
    using Img = const QImage &;
    using Vals = const QList<int> &;

    // ---- Insert
    QAction *insertPic = editAction(tr("Insert\npicture"), QStringLiteral("image"));
    connect(insertPic, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->insertImage(); });
    page->addGroup(tr("Insert"))->addLarge(insertPic);

    // ---- Adjust
    auto *corrections = new QMenu(this);
    connect(corrections->addAction(tr("Brightness and contrast…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Brightness and contrast"), QStringLiteral("sun"), { { tr("Brightness"), -100, 100, 0, QString() }, { tr("Contrast"), -100, 100, 0, QString() } },
                       [](Img i, Vals v, double) { return PictureOps::brightnessContrast(i, v[0], v[1]); });
    });
    connect(corrections->addAction(tr("Saturation…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Saturation"), QStringLiteral("palette"), { { tr("Saturation"), 0, 200, 100, QStringLiteral(" %") } },
                       [](Img i, Vals v, double) { return PictureOps::saturation(i, v[0]); });
    });
    connect(corrections->addAction(tr("Sharpen…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Sharpen"), QStringLiteral("wand"), { { tr("Amount"), 0, 300, 80, QStringLiteral(" %") } },
                       [](Img i, Vals v, double) { return PictureOps::sharpen(i, v[0]); });
    });

    auto *colors = new QMenu(this);
    connect(colors->addAction(tr("Grayscale")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Grayscale"), QStringLiteral("palette"), {}, [](Img i, Vals, double) { return PictureOps::grayscale(i); });
    });
    connect(colors->addAction(tr("Sepia")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Sepia"), QStringLiteral("palette"), {}, [](Img i, Vals, double) { return PictureOps::sepia(i); });
    });
    connect(colors->addAction(tr("Invert colours")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Invert colours"), QStringLiteral("palette"), {}, [](Img i, Vals, double) { return PictureOps::invert(i); });
    });
    connect(colors->addAction(tr("Black and white…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Black and white"), QStringLiteral("palette"), { { tr("Threshold"), 0, 255, 128, QString() } },
                       [](Img i, Vals v, double) { return PictureOps::blackAndWhite(i, v[0]); });
    });
    connect(colors->addAction(tr("Recolor…")), &QAction::triggered, this, [this] {
        static QColor tintColor(QStringLiteral("#2F4FD8"));
        runPictureTool(tr("Recolor"), QStringLiteral("palette"), { { tr("Strength"), 0, 100, 75, QStringLiteral(" %") } },
                       [](Img i, Vals v, double) { return PictureOps::tint(i, tintColor, v[0]); }, false, &tintColor);
    });

    auto *artistic = new QMenu(this);
    connect(artistic->addAction(tr("Blur…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Blur"), QStringLiteral("wand"), { { tr("Radius"), 1, 30, 6, QStringLiteral(" px") } },
                       [](Img i, Vals v, double s) { return PictureOps::blur(i, qMax(1, qRound(v[0] * s))); });
    });
    connect(artistic->addAction(tr("Pixelate…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Pixelate"), QStringLiteral("wand"), { { tr("Block size"), 2, 80, 12, QStringLiteral(" px") } },
                       [](Img i, Vals v, double s) { return PictureOps::pixelate(i, qMax(2, qRound(v[0] * s))); });
    });
    connect(artistic->addAction(tr("Emboss")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Emboss"), QStringLiteral("wand"), {}, [](Img i, Vals, double) { return PictureOps::emboss(i); });
    });
    connect(artistic->addAction(tr("Pencil sketch")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Pencil sketch"), QStringLiteral("wand"), {}, [](Img i, Vals, double) { return PictureOps::sketch(i); });
    });

    QAction *removeBg = editAction(tr("Remove\nbackground"), QStringLiteral("wand"));
    connect(removeBg, &QAction::triggered, this, [this] {
        runPictureTool(tr("Remove background"), QStringLiteral("wand"), { { tr("Tolerance"), 0, 100, 12, QStringLiteral(" %") } },
                       [](Img i, Vals v, double) { return PictureOps::removeBackground(i, v[0]); });
    });
    RibbonGroup *adjust = page->addGroup(tr("Adjust"));
    adjust->addLarge(makeAction(tr("Corrections"), QStringLiteral("sun")), corrections);
    adjust->addLarge(makeAction(tr("Color"), QStringLiteral("palette")), colors);
    adjust->addLarge(makeAction(tr("Artistic\neffects"), QStringLiteral("wand")), artistic);
    adjust->addLarge(removeBg);

    // ---- Picture styles
    auto *styles = new QMenu(this);
    connect(styles->addAction(tr("Rounded corners…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Rounded corners"), QStringLiteral("frame"), { { tr("Roundness"), 0, 50, 20, QStringLiteral(" %") } },
                       [](Img i, Vals v, double) { return PictureOps::roundCorners(i, v[0]); });
    });
    connect(styles->addAction(tr("Oval / circle")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Oval"), QStringLiteral("frame"), {}, [](Img i, Vals, double) { return PictureOps::roundCorners(i, 50); });
    });
    connect(styles->addAction(tr("Soft shadow…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Soft shadow"), QStringLiteral("shadow"), { { tr("Distance"), 0, 40, 8, QStringLiteral(" px") }, { tr("Softness"), 1, 30, 10, QStringLiteral(" px") } },
                       [](Img i, Vals v, double s) { return PictureOps::shadow(i, qRound(v[0] * s), qMax(1, qRound(v[1] * s))); });
    });
    QAction *borderAct = editAction(tr("Picture\nborder"), QStringLiteral("frame"));
    connect(borderAct, &QAction::triggered, this, [this] {
        static QColor borderColor(QStringLiteral("#1B1E27"));
        runPictureTool(tr("Picture border"), QStringLiteral("frame"), { { tr("Width"), 1, 40, 4, QStringLiteral(" px") } },
                       [](Img i, Vals v, double s) { return PictureOps::border(i, borderColor, qMax(1, qRound(v[0] * s))); }, false, &borderColor);
    });
    QAction *transparency = editAction(tr("Trans-\nparency"), QStringLiteral("droplet"));
    connect(transparency, &QAction::triggered, this, [this] {
        runPictureTool(tr("Transparency"), QStringLiteral("droplet"), { { tr("Transparency"), 0, 100, 30, QStringLiteral(" %") } },
                       [](Img i, Vals v, double) { return PictureOps::opacity(i, 100 - v[0]); });
    });
    RibbonGroup *style = page->addGroup(tr("Picture styles"));
    style->addLarge(makeAction(tr("Styles"), QStringLiteral("frame")), styles);
    style->addLarge(borderAct);
    style->addLarge(transparency);

    // ---- Size
    auto *crop = new QMenu(this);
    connect(crop->addAction(tr("Crop edges…")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Crop"), QStringLiteral("crop"),
                       { { tr("Left"), 0, 45, 0, QStringLiteral(" %") }, { tr("Top"), 0, 45, 0, QStringLiteral(" %") },
                         { tr("Right"), 0, 45, 0, QStringLiteral(" %") }, { tr("Bottom"), 0, 45, 0, QStringLiteral(" %") } },
                       [](Img i, Vals v, double) { return PictureOps::crop(i, v[0], v[1], v[2], v[3]); });
    });
    crop->addSeparator();
    const struct { const char *t; double aspect; } ratios[] = { { "Square (1:1)", 1.0 }, { "Photo (4:3)", 4.0 / 3 }, { "Photo (3:2)", 1.5 },
                                                              { "Widescreen (16:9)", 16.0 / 9 }, { "Portrait (3:4)", 3.0 / 4 } };
    for (const auto &r : ratios)
        connect(crop->addAction(tr(r.t)), &QAction::triggered, this, [this, a = r.aspect] {
            runPictureTool(tr("Crop"), QStringLiteral("crop"), {}, [a](Img i, Vals, double) { return PictureOps::cropToAspect(i, a); });
        });
    QAction *resize = editAction(tr("Resize…"), QStringLiteral("fit-width"));
    connect(resize, &QAction::triggered, this, [this] { resizePictureDialog(); });

    auto *rotate = new QMenu(this);
    const struct { const char *t; int deg; } turns[] = { { "Rotate right 90°", 90 }, { "Rotate left 90°", -90 }, { "Rotate 180°", 180 } };
    for (const auto &t : turns)
        connect(rotate->addAction(tr(t.t)), &QAction::triggered, this, [this, deg = t.deg] {
            runPictureTool(tr("Rotate"), QStringLiteral("rotate"), {}, [deg](Img i, Vals, double) { return PictureOps::rotate(i, deg); });
        });
    rotate->addSeparator();
    connect(rotate->addAction(tr("Flip horizontally")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Flip"), QStringLiteral("rotate"), {}, [](Img i, Vals, double) { return PictureOps::flip(i, true); });
    });
    connect(rotate->addAction(tr("Flip vertically")), &QAction::triggered, this, [this] {
        runPictureTool(tr("Flip"), QStringLiteral("rotate"), {}, [](Img i, Vals, double) { return PictureOps::flip(i, false); });
    });
    RibbonGroup *size = page->addGroup(tr("Size"));
    size->addLarge(makeAction(tr("Crop"), QStringLiteral("crop")), crop);
    size->addLarge(resize);
    size->addLarge(makeAction(tr("Rotate"), QStringLiteral("rotate")), rotate);

    // ---- Arrange
    QAction *left = editAction(tr("Align left"), QStringLiteral("align-left"));
    QAction *center = editAction(tr("Center"), QStringLiteral("align-center"));
    QAction *right = editAction(tr("Align right"), QStringLiteral("align-right"));
    connect(left, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->setImageAlignment(Qt::AlignLeft); });
    connect(center, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->setImageAlignment(Qt::AlignHCenter); });
    connect(right, &QAction::triggered, this, [this] { if (auto *d = wordDoc()) d->setImageAlignment(Qt::AlignRight); });
    RibbonGroup *arrange = page->addGroup(tr("Arrange"));
    arrange->beginColumn();
    arrange->addSmall(left);
    arrange->addSmall(center);
    arrange->addSmall(right);

    // ---- Accessibility and file size
    QAction *alt = editAction(tr("Alt text"), QStringLiteral("accessibility"));
    connect(alt, &QAction::triggered, this, [this] { altTextDialog(); });
    QAction *compress = editAction(tr("Compress"), QStringLiteral("compress"));
    connect(compress, &QAction::triggered, this, [this] {
        runPictureTool(tr("Compress picture"), QStringLiteral("compress"), { { tr("Largest width"), 300, 4000, 1600, QStringLiteral(" px") }, { tr("Quality"), 10, 100, 75, QStringLiteral(" %") } },
                       [](Img i, Vals v, double s) { return PictureOps::reencode(PictureOps::scaleToWidth(i, qMax(16, qRound(v[0] * s))), v[1]); }, true);
    });
    RibbonGroup *access = page->addGroup(tr("Accessibility & size"));
    access->addLarge(alt);
    access->addLarge(compress);

    // ---- the menu that opens when you right-click a picture
    crop->setTitle(tr("Crop"));
    rotate->setTitle(tr("Rotate and flip"));
    corrections->setTitle(tr("Corrections"));
    colors->setTitle(tr("Color"));
    artistic->setTitle(tr("Artistic effects"));
    styles->setTitle(tr("Picture styles"));
    auto *align = new QMenu(tr("Align"), this);
    align->addAction(left);
    align->addAction(center);
    align->addAction(right);
    m_pictureMenu = new QMenu(this);
    m_pictureMenu->addAction(crop->menuAction());
    m_pictureMenu->addAction(resize);
    m_pictureMenu->addAction(rotate->menuAction());
    m_pictureMenu->addSeparator();
    m_pictureMenu->addAction(corrections->menuAction());
    m_pictureMenu->addAction(colors->menuAction());
    m_pictureMenu->addAction(artistic->menuAction());
    m_pictureMenu->addAction(styles->menuAction());
    m_pictureMenu->addAction(removeBg);
    m_pictureMenu->addSeparator();
    m_pictureMenu->addAction(borderAct);
    m_pictureMenu->addAction(transparency);
    m_pictureMenu->addAction(align->menuAction());
    m_pictureMenu->addSeparator();
    m_pictureMenu->addAction(alt);
    m_pictureMenu->addAction(compress);
}

void WordWorkspace::hookPictureSignals(WordDocument *d)
{
    if (d->property("pictureHooked").toBool()) return;
    d->setProperty("pictureHooked", true);
    connect(d, &WordDocument::pictureMenuRequested, this, [this](const QPoint &globalPos) {
        if (m_pictureMenu) m_pictureMenu->exec(globalPos);
    });
    connect(d, &WordDocument::pictureActivated, this, [this] { m_ribbon->setCurrentIndex(m_pictureTab); }); // like Word: double click opens the picture tools
}
