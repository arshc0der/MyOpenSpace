// MyWord: the features that used to be "under development" and now work: comments, quick parts, shapes, icons,
// WordArt, charts, screenshots, citations, bibliography, figures, index, writing and accessibility checks,
// document comparison, printing and a basic mail merge.
#include "wordworkspace.h"

#include <QTextCursor>
#include <QTextDocumentFragment>
#include <QTextEdit>

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QSpinBox>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>
#include <QIcon>
#include <algorithm>
#include <cmath>

#include "myword/document/worddocument.h"
#include "myword/editor/pageview.h"
#include "myword/importexport/docxio.h"
#include "core/iconprovider.h"
#include "ui/dialogs/themeddialog.h"
#include "ui/ribbon/ribbon.h"

namespace {

void notice(QWidget *parent, const QString &title, const QString &text, const QString &icon)
{
    ThemedDialog dlg(parent, title, QString(), icon);
    auto *body = new QLabel(text, &dlg);
    body->setWordWrap(true);
    dlg.content()->addWidget(body);
    dlg.addCloseButton(QObject::tr("OK"));
    dlg.exec();
}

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

// ---- small JSON stores in the application settings
QList<QVariantMap> loadList(const QString &key)
{
    QList<QVariantMap> out;
    const QJsonArray arr = QJsonDocument::fromJson(QSettings().value(key).toByteArray()).array();
    for (const QJsonValue &v : arr) out.append(v.toObject().toVariantMap());
    return out;
}

void saveList(const QString &key, const QList<QVariantMap> &list)
{
    QJsonArray arr;
    for (const QVariantMap &m : list) arr.append(QJsonObject::fromVariantMap(m));
    QSettings().setValue(key, QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

// ---- drawing of generated pictures
const QStringList kPalette = { "#4F6BED", "#2FC48D", "#FF8A4C", "#2DA6FF", "#E5484D", "#9B59B6", "#F2C94C", "#1F9D6B" };

QImage renderShape(int type, const QSize &size, const QColor &fill, const QColor &line, int lineWidth)
{
    QImage img(size * 2, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(2, 2);
    p.setPen(lineWidth > 0 ? QPen(line, lineWidth, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin) : QPen(Qt::NoPen));
    p.setBrush(fill);
    const qreal m = qMax(1, lineWidth) / 2.0 + 1;
    const QRectF r(m, m, size.width() - 2 * m, size.height() - 2 * m);
    switch (type) {
    case 0: p.drawRect(r); break;
    case 1: p.drawRoundedRect(r, qMin(r.width(), r.height()) * 0.18, qMin(r.width(), r.height()) * 0.18); break;
    case 2: p.drawEllipse(r); break;
    case 3: p.drawPolygon(QPolygonF({ QPointF(r.center().x(), r.top()), r.bottomRight(), r.bottomLeft() })); break;
    case 4: p.drawPolygon(QPolygonF({ r.topLeft(), r.bottomRight(), r.bottomLeft() })); break;
    case 5: p.drawPolygon(QPolygonF({ QPointF(r.center().x(), r.top()), QPointF(r.right(), r.center().y()), QPointF(r.center().x(), r.bottom()), QPointF(r.left(), r.center().y()) })); break;
    case 6: {
        const qreal q = r.width() * 0.25;
        p.drawPolygon(QPolygonF({ QPointF(r.left() + q, r.top()), QPointF(r.right() - q, r.top()), QPointF(r.right(), r.center().y()),
                                   QPointF(r.right() - q, r.bottom()), QPointF(r.left() + q, r.bottom()), QPointF(r.left(), r.center().y()) }));
        break;
    }
    case 7: {
        QPolygonF star;
        const QPointF c = r.center();
        const qreal outer = qMin(r.width(), r.height()) / 2.0, inner = outer * 0.4;
        for (int i = 0; i < 10; ++i) {
            const qreal ang = -M_PI / 2 + i * M_PI / 5;
            const qreal rad = (i % 2 == 0) ? outer : inner;
            star << QPointF(c.x() + rad * std::cos(ang), c.y() + rad * std::sin(ang));
        }
        p.drawPolygon(star);
        break;
    }
    default: { // arrow pointing right
        const qreal h = r.height(), shaft = h * 0.3, head = r.width() * 0.35;
        p.drawPolygon(QPolygonF({ QPointF(r.left(), r.center().y() - shaft), QPointF(r.right() - head, r.center().y() - shaft), QPointF(r.right() - head, r.top()),
                                   QPointF(r.right(), r.center().y()), QPointF(r.right() - head, r.bottom()), QPointF(r.right() - head, r.center().y() + shaft),
                                   QPointF(r.left(), r.center().y() + shaft) }));
        break;
    }
    }
    p.end();
    return img.convertToFormat(QImage::Format_ARGB32);
}

QImage renderWordArt(const QString &text, int style, int pointSize)
{
    QFont f(QStringLiteral("Arial Black"));
    f.setStyleHint(QFont::SansSerif);
    f.setBold(true);
    f.setPixelSize(qMax(12, pointSize * 4 / 3));
    QPainterPath path;
    path.addText(0, 0, f, text);
    const QRectF br = path.boundingRect();
    const int pad = 28;
    QImage img(int(br.width()) + 2 * pad, int(br.height()) + 2 * pad, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(pad - br.left(), pad - br.top());
    QLinearGradient g(br.topLeft(), br.bottomLeft());
    if (style == 0) {
        g.setColorAt(0, QColor("#2DA6FF"));
        g.setColorAt(1, QColor("#1B3FD1"));
        p.fillPath(path, g);
        p.strokePath(path, QPen(QColor("#0A1F7A"), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    } else if (style == 1) {
        p.strokePath(path, QPen(QColor("#2F4FD8"), 3.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    } else if (style == 2) {
        p.save();
        p.translate(6, 7);
        p.fillPath(path, QColor(0, 0, 0, 90));
        p.restore();
        g.setColorAt(0, QColor("#FFB347"));
        g.setColorAt(1, QColor("#E8702A"));
        p.fillPath(path, g);
    } else {
        QLinearGradient rg(br.topLeft(), br.topRight());
        const char *cols[] = { "#E5484D", "#FF8A4C", "#F2C94C", "#2FC48D", "#2DA6FF", "#9B59B6" };
        for (int i = 0; i < 6; ++i) rg.setColorAt(i / 5.0, QColor(cols[i]));
        p.fillPath(path, rg);
        p.strokePath(path, QPen(QColor(0, 0, 0, 70), 1.5));
    }
    p.end();
    return img.convertToFormat(QImage::Format_ARGB32);
}

QImage renderChart(int type, const QString &title, const QList<QPair<QString, double>> &data)
{
    QImage img(780, 470, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    QFont tf(QStringLiteral("Arial"), 15, QFont::Bold);
    p.setFont(tf);
    p.setPen(QColor("#1B1E27"));
    p.drawText(QRectF(0, 12, img.width(), 36), Qt::AlignCenter, title);
    QFont f(QStringLiteral("Arial"), 10);
    p.setFont(f);
    if (data.isEmpty()) return img;

    double maxV = 0, total = 0;
    for (const auto &d : data) {
        maxV = qMax(maxV, d.second);
        total += qMax(0.0, d.second);
    }
    if (type == 2) { // pie
        const QRectF pie(60, 70, 320, 320);
        double start = 90 * 16;
        for (int i = 0; i < data.size(); ++i) {
            const double span = total > 0 ? -qMax(0.0, data[i].second) / total * 360.0 * 16 : 0;
            p.setBrush(QColor(kPalette[i % kPalette.size()]));
            p.setPen(QPen(Qt::white, 2));
            p.drawPie(pie, int(start), int(span));
            start += span;
            const QRectF swatch(430, 100 + i * 28, 16, 16);
            p.setPen(Qt::NoPen);
            p.drawRect(swatch);
            p.setPen(QColor("#1B1E27"));
            const double pct = total > 0 ? data[i].second / total * 100.0 : 0;
            p.drawText(QRectF(456, 96 + i * 28, 300, 24), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("%1 (%2%)").arg(data[i].first).arg(pct, 0, 'f', 1));
        }
        return img;
    }
    // axes with a "nice" top value
    double step = 1;
    const double raw = maxV / 5.0;
    if (raw > 0) {
        const double mag = std::pow(10.0, std::floor(std::log10(raw)));
        const double norm = raw / mag;
        step = (norm <= 1 ? 1 : norm <= 2 ? 2 : norm <= 5 ? 5 : 10) * mag;
    }
    const double top = step * std::ceil(maxV / step > 0 ? maxV / step : 1);
    const QRectF plot(70, 70, img.width() - 100, img.height() - 130);
    p.setPen(QColor("#D5DCF5"));
    for (double v = 0; v <= top + step / 2; v += step) {
        const qreal y = plot.bottom() - plot.height() * v / top;
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(QColor("#5B6478"));
        p.drawText(QRectF(0, y - 10, plot.left() - 8, 20), Qt::AlignRight | Qt::AlignVCenter, QString::number(v, 'g', 6));
        p.setPen(QColor("#D5DCF5"));
    }
    const qreal slot = plot.width() / data.size();
    QPolygonF line;
    for (int i = 0; i < data.size(); ++i) {
        const qreal h = plot.height() * qMax(0.0, data[i].second) / top;
        const qreal cx = plot.left() + slot * (i + 0.5);
        if (type == 0) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(kPalette[0]));
            p.drawRoundedRect(QRectF(cx - slot * 0.3, plot.bottom() - h, slot * 0.6, h), 3, 3);
        } else {
            line << QPointF(cx, plot.bottom() - h);
        }
        p.setPen(QColor("#1B1E27"));
        p.drawText(QRectF(cx - slot / 2, plot.bottom() + 6, slot, 40), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, data[i].first);
    }
    if (type == 1) {
        p.setPen(QPen(QColor(kPalette[0]), 3));
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(line);
        p.setBrush(QColor(kPalette[0]));
        for (const QPointF &pt : std::as_const(line)) p.drawEllipse(pt, 5, 5);
    }
    return img;
}

// Full-screen overlay for "Screen clipping": drag a rectangle, the area under it becomes a picture.
class ClipOverlay : public QWidget
{
public:
    ClipOverlay(const QPixmap &shot, std::function<void(const QImage &)> done)
        : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint), m_shot(shot), m_done(std::move(done))
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setCursor(Qt::CrossCursor);
    }

protected:
    QRect toShot(const QRect &r) const
    {
        const double sx = m_shot.width() / double(width()), sy = m_shot.height() / double(height());
        return QRect(qRound(r.x() * sx), qRound(r.y() * sy), qRound(r.width() * sx), qRound(r.height() * sy));
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.drawPixmap(rect(), m_shot);
        p.fillRect(rect(), QColor(0, 0, 0, 120));
        if (!m_sel.isNull()) {
            p.drawPixmap(m_sel, m_shot, toShot(m_sel));
            p.setPen(QPen(QColor("#4F6BED"), 2));
            p.setBrush(Qt::NoBrush);
            p.drawRect(m_sel);
        }
        p.setPen(Qt::white);
        p.drawText(24, 36, QObject::tr("Drag to select an area. Press Esc to cancel."));
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        m_start = e->position().toPoint();
        m_sel = QRect();
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        m_sel = QRect(m_start, e->position().toPoint()).normalized();
        update();
    }
    void mouseReleaseEvent(QMouseEvent *) override
    {
        const QRect area = toShot(m_sel);
        const bool ok = m_sel.width() > 4 && m_sel.height() > 4;
        const auto done = m_done;
        const QImage img = ok ? m_shot.copy(area).toImage() : QImage();
        close();
        if (ok && done) done(img);
    }
    void keyPressEvent(QKeyEvent *e) override
    {
        if (e->key() == Qt::Key_Escape) close();
    }

private:
    QPixmap m_shot;
    std::function<void(const QImage &)> m_done;
    QPoint m_start;
    QRect m_sel;
};

// ---- citations
QString surnameOf(const QString &author)
{
    const QString a = author.trimmed();
    return a.contains(QLatin1Char(',')) ? a.section(QLatin1Char(','), 0, 0).trimmed() : a.section(QLatin1Char(' '), -1).trimmed();
}

QString citationFor(const QString &style, const QVariantMap &s)
{
    const QString name = surnameOf(s.value(QStringLiteral("author")).toString());
    const QString year = s.value(QStringLiteral("year")).toString();
    if (style == QLatin1String("MLA")) return QStringLiteral("(%1)").arg(name);
    if (style == QLatin1String("Chicago")) return QStringLiteral("(%1 %2)").arg(name, year).trimmed();
    return year.isEmpty() ? QStringLiteral("(%1)").arg(name) : QStringLiteral("(%1, %2)").arg(name, year); // APA and Harvard
}

QString entryFor(const QString &style, const QVariantMap &s)
{
    const QString author = s.value(QStringLiteral("author")).toString().trimmed(), title = s.value(QStringLiteral("title")).toString().trimmed();
    const QString year = s.value(QStringLiteral("year")).toString().trimmed(), publisher = s.value(QStringLiteral("publisher")).toString().trimmed();
    const QString url = s.value(QStringLiteral("url")).toString().trimmed();
    QString out;
    if (style == QLatin1String("MLA")) out = QStringLiteral("%1. %2. %3, %4.").arg(author, title, publisher, year);
    else if (style == QLatin1String("Chicago")) out = QStringLiteral("%1. %2. %3. %4.").arg(author, year, title, publisher);
    else if (style == QLatin1String("Harvard")) out = QStringLiteral("%1 (%2) %3. %4.").arg(author, year, title, publisher);
    else out = QStringLiteral("%1. (%2). %3. %4.").arg(author, year, title, publisher); // APA
    out.replace(QStringLiteral(", ."), QStringLiteral(".")).replace(QStringLiteral("  "), QStringLiteral(" ")).replace(QStringLiteral(" ."), QStringLiteral("."));
    if (!url.isEmpty()) out += QLatin1Char(' ') + url;
    return out;
}

bool editSource(QWidget *parent, QVariantMap *source)
{
    ThemedDialog dlg(parent, QObject::tr("Source"), QObject::tr("Details of a book, article or web page you cite."), QStringLiteral("book"));
    auto *type = new QComboBox(&dlg);
    type->addItems({ QObject::tr("Book"), QObject::tr("Journal article"), QObject::tr("Website"), QObject::tr("Report") });
    type->setCurrentText(source->value(QStringLiteral("type"), QObject::tr("Book")).toString());
    auto *author = new QLineEdit(source->value(QStringLiteral("author")).toString(), &dlg);
    author->setPlaceholderText(QObject::tr("Last, First  (or First Last)"));
    auto *title = new QLineEdit(source->value(QStringLiteral("title")).toString(), &dlg);
    auto *year = new QLineEdit(source->value(QStringLiteral("year")).toString(), &dlg);
    auto *publisher = new QLineEdit(source->value(QStringLiteral("publisher")).toString(), &dlg);
    auto *url = new QLineEdit(source->value(QStringLiteral("url")).toString(), &dlg);
    dlg.form()->addRow(QObject::tr("Type"), type);
    dlg.form()->addRow(QObject::tr("Author"), author);
    dlg.form()->addRow(QObject::tr("Title"), title);
    dlg.form()->addRow(QObject::tr("Year"), year);
    dlg.form()->addRow(QObject::tr("Publisher"), publisher);
    dlg.form()->addRow(QObject::tr("Web address"), url);
    dlg.addOkCancel(QObject::tr("Save"));
    if (dlg.exec() != QDialog::Accepted || author->text().trimmed().isEmpty() || title->text().trimmed().isEmpty()) return false;
    (*source)[QStringLiteral("type")] = type->currentText();
    (*source)[QStringLiteral("author")] = author->text().trimmed();
    (*source)[QStringLiteral("title")] = title->text().trimmed();
    (*source)[QStringLiteral("year")] = year->text().trimmed();
    (*source)[QStringLiteral("publisher")] = publisher->text().trimmed();
    (*source)[QStringLiteral("url")] = url->text().trimmed();
    return true;
}

QString currentStyle() { return QSettings().value(QStringLiteral("myword/citeStyle"), QStringLiteral("APA")).toString(); }

// ---- comma / semicolon / tab separated lists for the mail merge
QList<QStringList> parseCsv(const QString &text)
{
    QString first = text.section(QLatin1Char('\n'), 0, 0);
    QChar sep = QLatin1Char(',');
    if (first.count(QLatin1Char('\t')) > first.count(sep)) sep = QLatin1Char('\t');
    if (first.count(QLatin1Char(';')) > first.count(sep)) sep = QLatin1Char(';');
    QList<QStringList> rows;
    QStringList row;
    QString field;
    bool quoted = false;
    for (int i = 0; i < text.size(); ++i) {
        const QChar ch = text[i];
        if (quoted) {
            if (ch == QLatin1Char('"')) {
                if (i + 1 < text.size() && text[i + 1] == QLatin1Char('"')) { field += QLatin1Char('"'); ++i; }
                else quoted = false;
            } else {
                field += ch;
            }
        } else if (ch == QLatin1Char('"')) {
            quoted = true;
        } else if (ch == sep) {
            row << field.trimmed();
            field.clear();
        } else if (ch == QLatin1Char('\n') || ch == QLatin1Char('\r')) {
            if (ch == QLatin1Char('\r') && i + 1 < text.size() && text[i + 1] == QLatin1Char('\n')) ++i;
            row << field.trimmed();
            field.clear();
            if (!(row.size() == 1 && row[0].isEmpty())) rows << row;
            row.clear();
        } else {
            field += ch;
        }
    }
    if (!field.isEmpty() || !row.isEmpty()) {
        row << field.trimmed();
        rows << row;
    }
    return rows;
}

QString csvText(const QStringList &headers, const QList<QStringList> &rows)
{
    auto quote = [](const QString &s) { return s.contains(QLatin1Char(',')) || s.contains(QLatin1Char('"')) ? QStringLiteral("\"%1\"").arg(QString(s).replace(QLatin1Char('"'), QStringLiteral("\"\""))) : s; };
    QStringList lines;
    QStringList h;
    for (const QString &x : headers) h << quote(x);
    lines << h.join(QLatin1Char(','));
    for (const QStringList &r : rows) {
        QStringList q;
        for (const QString &x : r) q << quote(x);
        lines << q.join(QLatin1Char(','));
    }
    return lines.join(QLatin1Char('\n'));
}

QString mergeHtml(const QString &html, const QStringList &headers, const QStringList &row)
{
    QString out = html;
    for (int i = 0; i < headers.size(); ++i) {
        const QString value = (i < row.size() ? row[i] : QString()).toHtmlEscaped();
        out.replace(QStringLiteral("«%1»").arg(headers[i]), value);
        out.replace(QStringLiteral("&laquo;%1&raquo;").arg(headers[i]), value);
    }
    return out;
}

QString bodyOf(const QString &html)
{
    const QRegularExpression re(QStringLiteral("<body[^>]*>(.*)</body>"), QRegularExpression::DotMatchesEverythingOption);
    const QRegularExpressionMatch m = re.match(html);
    return m.hasMatch() ? m.captured(1) : html;
}

} // namespace

// ================================================================== registry of working features

void WordWorkspace::registerFeatures()
{
    auto doc = [this](const std::function<void(WordDocument *)> &fn) {
        return [this, fn] { if (auto *d = wordDoc()) fn(d); };
    };
    auto &h = m_featureHandlers;
    h[QStringLiteral("Shapes")] = [this] { shapesDialog(); };
    h[QStringLiteral("Icons")] = [this] { iconsDialog(); };
    h[QStringLiteral("Chart")] = [this] { chartDialog(); };
    h[QStringLiteral("Screenshot")] = [this] { takeScreenshot(false); };
    h[QStringLiteral("Screen clipping")] = [this] { takeScreenshot(true); };
    h[QStringLiteral("WordArt")] = [this] { wordArtDialog(); };
    h[QStringLiteral("Quick parts")] = [this] { quickPartsDialog(); };
    h[QStringLiteral("Building blocks")] = [this] { quickPartsDialog(); };
    h[QStringLiteral("AutoText")] = [this] { quickPartsDialog(); };
    h[QStringLiteral("Drop cap")] = doc([](WordDocument *d) { d->applyDropCap(); });
    h[QStringLiteral("Text effects")] = doc([](WordDocument *d) { d->toggleTextOutline(); });
    h[QStringLiteral("New comment")] = [this] { commentDialog(); };
    h[QStringLiteral("Delete comment")] = [this] { commentsPaneDialog(); };
    h[QStringLiteral("Previous comment")] = doc([this](WordDocument *d) { if (!d->stepComment(false)) notice(window(), tr("Comments"), tr("There are no comments in this document."), QStringLiteral("comment")); });
    h[QStringLiteral("Next comment")] = doc([this](WordDocument *d) { if (!d->stepComment(true)) notice(window(), tr("Comments"), tr("There are no comments in this document."), QStringLiteral("comment")); });
    h[QStringLiteral("Editor")] = [this] { editorCheckDialog(); };
    h[QStringLiteral("Check accessibility")] = [this] { accessibilityDialog(); };
    h[QStringLiteral("Compare two documents")] = [this] { compareDialog(); };
    h[QStringLiteral("Manage sources")] = [this] { sourcesDialog(); };
    h[QStringLiteral("Insert citation")] = [this] { citationDialog(); };
    h[QStringLiteral("Bibliography")] = [this] { bibliographyAction(); };
    h[QStringLiteral("Table of figures")] = [this] { figuresDialog(); };
    h[QStringLiteral("Insert index")] = doc([](WordDocument *d) { d->insertIndex(); });
    h[QStringLiteral("Mark entry")] = [this] { indexMarkDialog(); };
    for (const char *style : { "APA", "MLA", "Chicago", "Harvard" }) {
        const QString s = QString::fromLatin1(style);
        h[s] = [this, s] {
            QSettings().setValue(QStringLiteral("myword/citeStyle"), s);
            notice(window(), tr("Citation style"), tr("Citations and bibliographies will now use %1 style.").arg(s), QStringLiteral("quote"));
        };
    }
    h[QStringLiteral("Read aloud")] = [this] { readAloud(); };
    h[QStringLiteral("Themes")] = [this] { themesDialog(); };
    h[QStringLiteral("Colors")] = [this] { colorsDialog(); };
    h[QStringLiteral("Print")] = doc([](WordDocument *d) { d->printViaPdf(); });
    h[QStringLiteral("Print preview")] = doc([](WordDocument *d) { d->printViaPdf(); });
    h[QStringLiteral("Line numbers")] = doc([](WordDocument *d) { PageSetup ps = d->pageSetup(); ps.lineNumbers = !ps.lineNumbers; d->setPageSetup(ps); d->view()->viewport()->update(); });
    h[QStringLiteral("Gridlines")] = doc([](WordDocument *d) { d->view()->setGridlines(!d->view()->gridlines()); });
    h[QStringLiteral("Use an existing list")] = [this] { mergeLoadCsv(); };
    h[QStringLiteral("Type a new list")] = [this] { mergeTypeList(); };
    h[QStringLiteral("Edit recipient list")] = [this] { mergeTypeList(); };
    h[QStringLiteral("Insert merge field")] = [this] { mergeInsertField(); };
    h[QStringLiteral("Address block")] = [this] { mergeAddressBlock(); };
    h[QStringLiteral("Greeting line")] = [this] { mergeGreeting(); };
    h[QStringLiteral("Preview results")] = [this] { mergePreview(); };
    h[QStringLiteral("Check for errors")] = [this] { mergeCheck(); };
    h[QStringLiteral("Edit individual documents")] = [this] { mergeFinish(false); };
    h[QStringLiteral("Print documents")] = [this] { mergeFinish(true); };
    h[QStringLiteral("Letters")] = [this] {
        notice(window(), tr("Letters"), tr("1. Choose recipients (Mailings → Select recipients).\n2. Write your letter and insert merge fields.\n3. Preview, then choose Finish & merge."), QStringLiteral("merge"));
    };
}

// ================================================================== comments

void WordWorkspace::commentDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    QSettings settings;
    ThemedDialog dlg(window(), tr("New comment"), tr("Adds a note to the selected text. Hover over highlighted text to read it."), QStringLiteral("comment"));
    const QString user = qEnvironmentVariable("USERNAME", qEnvironmentVariable("USER", tr("Me")));
    auto *author = new QLineEdit(settings.value(QStringLiteral("myword/author"), user).toString(), &dlg);
    auto *text = new QPlainTextEdit(&dlg);
    text->setPlaceholderText(tr("Write your comment"));
    text->setFixedHeight(100);
    dlg.form()->addRow(tr("Name"), author);
    dlg.form()->addRow(tr("Comment"), text);
    dlg.addOkCancel(tr("Add comment"));
    if (dlg.exec() != QDialog::Accepted) return;
    settings.setValue(QStringLiteral("myword/author"), author->text().trimmed());
    d->addComment(author->text().trimmed(), text->toPlainText());
}

void WordWorkspace::commentsPaneDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Comments"), tr("Every comment in this document."), QStringLiteral("comment"));
    auto *list = new QListWidget(&dlg);
    list->setMinimumHeight(180);
    auto refresh = [d, list] {
        list->clear();
        for (const WordDocument::Comment &c : d->comments()) {
            auto *item = new QListWidgetItem(QStringLiteral("%1: %2\n“%3”").arg(c.author, c.text, c.snippet.left(60)), list);
            item->setData(Qt::UserRole, c.position);
        }
    };
    refresh();
    dlg.content()->addWidget(list);
    dlg.addButton(tr("Go to"), [&] {
        if (list->currentItem() && d->goToComment(list->currentItem()->data(Qt::UserRole).toInt())) dlg.accept();
    });
    dlg.addButton(tr("Delete"), [&] {
        if (!list->currentItem()) return;
        d->deleteComment(list->currentItem()->data(Qt::UserRole).toInt());
        refresh();
    });
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

// ================================================================== quick parts

void WordWorkspace::quickPartsDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    const QString key = QStringLiteral("myword/quickparts");
    QList<QVariantMap> parts = loadList(key);
    ThemedDialog dlg(window(), tr("Quick parts"), tr("Save a piece of your document and insert it again anywhere, in any document."), QStringLiteral("blocks"));
    auto *list = new QListWidget(&dlg);
    list->setMinimumHeight(170);
    auto refresh = [&] {
        list->clear();
        for (const QVariantMap &p : std::as_const(parts)) list->addItem(p.value(QStringLiteral("name")).toString());
    };
    refresh();
    dlg.content()->addWidget(list);
    dlg.addButton(tr("Save selection…"), [&] {
        const QTextCursor sel = d->view()->edit()->textCursor();
        if (!sel.hasSelection()) {
            notice(&dlg, tr("Quick parts"), tr("Select the text you want to save first, then open Quick parts again."), QStringLiteral("blocks"));
            return;
        }
        ThemedDialog ask(&dlg, tr("Save quick part"), QString(), QStringLiteral("blocks"));
        auto *name = new QLineEdit(sel.selectedText().left(30), &ask);
        ask.form()->addRow(tr("Name"), name);
        ask.addOkCancel(tr("Save"));
        if (ask.exec() != QDialog::Accepted || name->text().trimmed().isEmpty()) return;
        QVariantMap part;
        part[QStringLiteral("name")] = name->text().trimmed();
        part[QStringLiteral("html")] = sel.selection().toHtml();
        parts.append(part);
        saveList(key, parts);
        refresh();
    });
    dlg.addButton(tr("Delete"), [&] {
        const int row = list->currentRow();
        if (row < 0) return;
        parts.removeAt(row);
        saveList(key, parts);
        refresh();
    });
    dlg.addButton(tr("Insert"), [&] {
        const int row = list->currentRow();
        if (row < 0) return;
        d->view()->edit()->textCursor().insertHtml(parts[row].value(QStringLiteral("html")).toString());
        dlg.accept();
    }, true);
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

// ================================================================== generated pictures

void WordWorkspace::shapesDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    QColor fill(QStringLiteral("#4F6BED")), line(QStringLiteral("#1B3FD1"));
    ThemedDialog dlg(window(), tr("Shapes"), tr("Draws a shape and inserts it as a picture. You can then resize and style it with the Picture tab."), QStringLiteral("shape-star"));
    auto *type = new QComboBox(&dlg);
    type->addItems({ tr("Rectangle"), tr("Rounded rectangle"), tr("Oval"), tr("Triangle"), tr("Right triangle"), tr("Diamond"), tr("Hexagon"), tr("Star"), tr("Arrow") });
    auto *w = new QSpinBox(&dlg);
    w->setRange(20, 1200);
    w->setValue(240);
    w->setSuffix(tr(" px"));
    auto *h = new QSpinBox(&dlg);
    h->setRange(20, 1200);
    h->setValue(160);
    h->setSuffix(tr(" px"));
    auto *lineW = new QSpinBox(&dlg);
    lineW->setRange(0, 30);
    lineW->setValue(3);
    lineW->setSuffix(tr(" px"));
    auto *preview = new QLabel(&dlg);
    preview->setFixedSize(220, 130);
    preview->setAlignment(Qt::AlignCenter);
    auto refresh = [&] {
        const QImage img = renderShape(type->currentIndex(), QSize(qMax(20, w->value()), qMax(20, h->value())), fill, line, lineW->value());
        preview->setPixmap(QPixmap::fromImage(img.scaled(preview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    };
    for (QSpinBox *s : { w, h, lineW }) connect(s, &QSpinBox::valueChanged, &dlg, [&](int) { refresh(); });
    connect(type, &QComboBox::currentIndexChanged, &dlg, [&](int) { refresh(); });
    auto *fillBtn = colorButton(&dlg, &fill);
    auto *lineBtn = colorButton(&dlg, &line);
    connect(fillBtn, &QPushButton::clicked, &dlg, [&] { refresh(); });
    connect(lineBtn, &QPushButton::clicked, &dlg, [&] { refresh(); });
    dlg.form()->addRow(tr("Shape"), type);
    dlg.form()->addRow(tr("Width"), w);
    dlg.form()->addRow(tr("Height"), h);
    dlg.form()->addRow(tr("Fill"), fillBtn);
    dlg.form()->addRow(tr("Outline"), lineBtn);
    dlg.form()->addRow(tr("Outline width"), lineW);
    dlg.content()->addWidget(preview, 0, Qt::AlignHCenter);
    refresh();
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() == QDialog::Accepted) d->insertPicture(renderShape(type->currentIndex(), QSize(w->value(), h->value()), fill, line, lineW->value()));
}

void WordWorkspace::iconsDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    QColor color(QStringLiteral("#2F4FD8"));
    ThemedDialog dlg(window(), tr("Icons"), tr("Pick an icon, choose its colour and size, and insert it as a picture."), QStringLiteral("smile"));
    auto *search = new QLineEdit(&dlg);
    search->setPlaceholderText(tr("Search icons…"));
    auto *list = new QListWidget(&dlg);
    list->setViewMode(QListView::IconMode);
    list->setIconSize(QSize(34, 34));
    list->setGridSize(QSize(70, 62));
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setMinimumSize(520, 260);
    const QStringList files = QDir(QStringLiteral(":/icons")).entryList({ QStringLiteral("*.svg") }, QDir::Files, QDir::Name);
    const qreal dpr = dlg.devicePixelRatioF();
    for (const QString &f : files) {
        const QString name = f.left(f.size() - 4);
        auto *item = new QListWidgetItem(QIcon(Icons::pixmap(name, color, 34, dpr)), name.left(9), list);
        item->setData(Qt::UserRole, name);
        item->setToolTip(name);
    }
    connect(search, &QLineEdit::textChanged, &dlg, [list](const QString &t) {
        for (int i = 0; i < list->count(); ++i) list->item(i)->setHidden(!t.isEmpty() && !list->item(i)->data(Qt::UserRole).toString().contains(t, Qt::CaseInsensitive));
    });
    auto *size = new QSpinBox(&dlg);
    size->setRange(32, 512);
    size->setValue(128);
    size->setSuffix(tr(" px"));
    dlg.content()->addWidget(search);
    dlg.content()->addWidget(list);
    dlg.form()->addRow(tr("Colour"), colorButton(&dlg, &color));
    dlg.form()->addRow(tr("Size"), size);
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() != QDialog::Accepted || !list->currentItem()) return;
    d->insertPicture(Icons::pixmap(list->currentItem()->data(Qt::UserRole).toString(), color, size->value(), 1.0).toImage());
}

void WordWorkspace::wordArtDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("WordArt"), tr("Decorative text that is inserted as a picture."), QStringLiteral("wordart"));
    auto *text = new QLineEdit(tr("Your text"), &dlg);
    auto *style = new QComboBox(&dlg);
    style->addItems({ tr("Blue gradient"), tr("Outline"), tr("Orange with shadow"), tr("Rainbow") });
    auto *size = new QSpinBox(&dlg);
    size->setRange(18, 200);
    size->setValue(64);
    size->setSuffix(tr(" pt"));
    auto *preview = new QLabel(&dlg);
    preview->setFixedSize(420, 120);
    preview->setAlignment(Qt::AlignCenter);
    auto refresh = [&] {
        const QImage img = renderWordArt(text->text().isEmpty() ? QStringLiteral(" ") : text->text(), style->currentIndex(), size->value());
        preview->setPixmap(QPixmap::fromImage(img.scaled(preview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    };
    connect(text, &QLineEdit::textChanged, &dlg, [&](const QString &) { refresh(); });
    connect(style, &QComboBox::currentIndexChanged, &dlg, [&](int) { refresh(); });
    connect(size, &QSpinBox::valueChanged, &dlg, [&](int) { refresh(); });
    dlg.form()->addRow(tr("Text"), text);
    dlg.form()->addRow(tr("Style"), style);
    dlg.form()->addRow(tr("Size"), size);
    dlg.content()->addWidget(preview, 0, Qt::AlignHCenter);
    refresh();
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() == QDialog::Accepted && !text->text().isEmpty()) d->insertPicture(renderWordArt(text->text(), style->currentIndex(), size->value()));
}

void WordWorkspace::chartDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Chart"), tr("Type one value per line as  label, number. The chart is inserted as a picture."), QStringLiteral("chart-column"));
    auto *type = new QComboBox(&dlg);
    type->addItems({ tr("Column"), tr("Line"), tr("Pie") });
    auto *title = new QLineEdit(tr("Sales by month"), &dlg);
    auto *data = new QPlainTextEdit(QStringLiteral("Jan, 12\nFeb, 19\nMar, 7\nApr, 15\nMay, 22"), &dlg);
    data->setFixedHeight(120);
    auto *preview = new QLabel(&dlg);
    preview->setFixedSize(420, 255);
    preview->setAlignment(Qt::AlignCenter);
    auto parse = [&] {
        QList<QPair<QString, double>> out;
        for (const QString &line : data->toPlainText().split(QLatin1Char('\n'))) {
            const int comma = line.lastIndexOf(QLatin1Char(','));
            if (comma < 0) continue;
            bool ok = false;
            const double v = line.mid(comma + 1).trimmed().toDouble(&ok);
            if (ok) out.append({ line.left(comma).trimmed(), v });
        }
        return out;
    };
    auto refresh = [&] {
        const QImage img = renderChart(type->currentIndex(), title->text(), parse());
        preview->setPixmap(QPixmap::fromImage(img.scaled(preview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    };
    connect(type, &QComboBox::currentIndexChanged, &dlg, [&](int) { refresh(); });
    connect(title, &QLineEdit::textChanged, &dlg, [&](const QString &) { refresh(); });
    connect(data, &QPlainTextEdit::textChanged, &dlg, [&] { refresh(); });
    dlg.form()->addRow(tr("Type"), type);
    dlg.form()->addRow(tr("Title"), title);
    dlg.form()->addRow(tr("Data"), data);
    dlg.content()->addWidget(preview, 0, Qt::AlignHCenter);
    refresh();
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() == QDialog::Accepted && !parse().isEmpty()) d->insertPicture(renderChart(type->currentIndex(), title->text(), parse()));
}

void WordWorkspace::takeScreenshot(bool clip)
{
    QWidget *top = window();
    top->hide(); // so the picture shows what is behind MyOpenSpace
    QTimer::singleShot(450, this, [this, top, clip] {
        QScreen *screen = top->screen() ? top->screen() : QGuiApplication::primaryScreen();
        const QPixmap shot = screen->grabWindow(0);
        top->show();
        top->raise();
        top->activateWindow();
        auto insert = [this](const QImage &img) { if (auto *d = wordDoc()) d->insertPicture(img); };
        if (!clip) {
            insert(shot.toImage());
            return;
        }
        auto *overlay = new ClipOverlay(shot, insert);
        overlay->setGeometry(screen->geometry());
        overlay->showFullScreen();
    });
}

// ================================================================== references

void WordWorkspace::sourcesDialog()
{
    QList<QVariantMap> sources = loadList(QStringLiteral("myword/sources"));
    ThemedDialog dlg(window(), tr("Sources"), tr("The books, articles and web pages you cite. They are kept for all your documents."), QStringLiteral("book"));
    auto *list = new QListWidget(&dlg);
    list->setMinimumHeight(190);
    auto refresh = [&] {
        list->clear();
        for (const QVariantMap &s : std::as_const(sources))
            list->addItem(QStringLiteral("%1 (%2) — %3").arg(s.value(QStringLiteral("author")).toString(), s.value(QStringLiteral("year")).toString(), s.value(QStringLiteral("title")).toString()));
    };
    refresh();
    dlg.content()->addWidget(list);
    dlg.addButton(tr("Add"), [&] {
        QVariantMap s;
        if (editSource(&dlg, &s)) {
            sources.append(s);
            saveList(QStringLiteral("myword/sources"), sources);
            refresh();
        }
    });
    dlg.addButton(tr("Edit"), [&] {
        const int row = list->currentRow();
        if (row < 0) return;
        if (editSource(&dlg, &sources[row])) {
            saveList(QStringLiteral("myword/sources"), sources);
            refresh();
        }
    });
    dlg.addButton(tr("Delete"), [&] {
        const int row = list->currentRow();
        if (row < 0) return;
        sources.removeAt(row);
        saveList(QStringLiteral("myword/sources"), sources);
        refresh();
    });
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::citationDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    const QList<QVariantMap> sources = loadList(QStringLiteral("myword/sources"));
    if (sources.isEmpty()) {
        notice(window(), tr("Insert citation"), tr("Add a source first with References → Manage sources."), QStringLiteral("quote"));
        return;
    }
    const QString style = currentStyle();
    ThemedDialog dlg(window(), tr("Insert citation"), tr("Style: %1. Change it in References → Citation style.").arg(style), QStringLiteral("quote"));
    auto *list = new QListWidget(&dlg);
    list->setMinimumHeight(170);
    for (const QVariantMap &s : sources) list->addItem(QStringLiteral("%1 %2").arg(citationFor(style, s), s.value(QStringLiteral("title")).toString()));
    list->setCurrentRow(0);
    dlg.content()->addWidget(list);
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() == QDialog::Accepted && list->currentRow() >= 0) d->insertSymbol(citationFor(style, sources[list->currentRow()]));
}

void WordWorkspace::bibliographyAction()
{
    auto *d = wordDoc();
    if (!d) return;
    QList<QVariantMap> sources = loadList(QStringLiteral("myword/sources"));
    if (sources.isEmpty()) {
        notice(window(), tr("Bibliography"), tr("Add your sources first with References → Manage sources."), QStringLiteral("book"));
        return;
    }
    const QString style = currentStyle();
    std::sort(sources.begin(), sources.end(), [](const QVariantMap &a, const QVariantMap &b) { return surnameOf(a.value(QStringLiteral("author")).toString()).localeAwareCompare(surnameOf(b.value(QStringLiteral("author")).toString())) < 0; });
    QStringList lines;
    for (const QVariantMap &s : std::as_const(sources)) lines << entryFor(style, s);
    const QString heading = style == QLatin1String("MLA") ? tr("Works Cited") : style == QLatin1String("Chicago") ? tr("Bibliography") : tr("References");
    d->insertParagraphs(lines, true, heading);
}

void WordWorkspace::figuresDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Table of figures"), tr("Lists every caption of one kind with its page number."), QStringLiteral("list-dots"));
    auto *label = new QComboBox(&dlg);
    label->addItems({ tr("Figure"), tr("Table"), tr("Equation"), tr("Chart") });
    dlg.form()->addRow(tr("Caption label"), label);
    dlg.addOkCancel(tr("Insert"));
    if (dlg.exec() == QDialog::Accepted) d->insertTableOfFigures(label->currentText());
}

void WordWorkspace::indexMarkDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    QString preset = d->view()->edit()->textCursor().selectedText().trimmed();
    ThemedDialog dlg(window(), tr("Mark index entry"), tr("Select a word first. It will be listed in the index with its page number."), QStringLiteral("index"));
    auto *entry = new QLineEdit(preset, &dlg);
    dlg.form()->addRow(tr("Entry"), entry);
    dlg.addOkCancel(tr("Mark"));
    if (dlg.exec() == QDialog::Accepted) d->markIndexEntry(entry->text());
}

// ================================================================== checks

void WordWorkspace::editorCheckDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    const QString text = d->view()->edit()->toPlainText();
    QStringList findings;
    {
        const QRegularExpression repeated(QStringLiteral("\\b([A-Za-z']+)\\s+\\1\\b"), QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatchIterator it = repeated.globalMatch(text);
        int n = 0;
        while (it.hasNext() && n < 15) {
            findings << tr("Repeated word: “%1”").arg(it.next().captured(0).simplified());
            ++n;
        }
    }
    const int doubleSpaces = text.count(QRegularExpression(QStringLiteral("[^\\s]  +[^\\s]")));
    if (doubleSpaces > 0) findings << tr("%n place(s) with two spaces in a row (Home → Clean up text fixes this).", "", doubleSpaces);
    int longSentences = 0;
    for (const QString &s : text.split(QRegularExpression(QStringLiteral("[.!?]+\\s")), Qt::SkipEmptyParts))
        if (s.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts).size() > 35) ++longSentences;
    if (longSentences > 0) findings << tr("%n sentence(s) have more than 35 words. Shorter sentences are easier to read.", "", longSentences);
    const int very = text.count(QRegularExpression(QStringLiteral("\\bvery\\b"), QRegularExpression::CaseInsensitiveOption));
    if (very > 5) findings << tr("The word “very” is used %1 times. A stronger word can say more.").arg(very);
    if (text.contains(QRegularExpression(QStringLiteral("(^|[.!?]\\s+)[a-z]")))) findings << tr("Some sentences start with a lowercase letter.");

    const WordDocument::Stats s = d->stats();
    ThemedDialog dlg(window(), tr("Editor"), tr("%1 words, %2 paragraphs. About %3 minutes to read.").arg(s.words).arg(s.paragraphs).arg(qMax(1, s.words / 200)), QStringLiteral("edit"));
    if (findings.isEmpty()) {
        dlg.content()->addWidget(new QLabel(tr("No problems found. Nice writing!"), &dlg));
    } else {
        auto *list = new QListWidget(&dlg);
        list->addItems(findings);
        list->setMinimumHeight(180);
        dlg.content()->addWidget(list);
    }
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::accessibilityDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    const QStringList issues = d->accessibilityIssues();
    ThemedDialog dlg(window(), tr("Accessibility"), issues.isEmpty() ? tr("No problems found.") : tr("These things could make the document hard for some people to read."), QStringLiteral("accessibility"));
    if (issues.isEmpty()) {
        dlg.content()->addWidget(new QLabel(tr("Every picture has alt text and the headings look fine."), &dlg));
    } else {
        auto *list = new QListWidget(&dlg);
        list->addItems(issues);
        list->setMinimumHeight(140);
        dlg.content()->addWidget(list);
    }
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::compareDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    const QString path = QFileDialog::getOpenFileName(window(), tr("Choose the document to compare with"), QString(), tr("Documents (*.docx *.html *.htm *.md *.txt)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        notice(window(), tr("Compare"), tr("That file could not be opened."), QStringLiteral("compare"));
        return;
    }
    const QByteArray bytes = file.readAll();
    QTextDocument other;
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("docx")) {
        QString err;
        PageSetup ps;
        if (!DocxIO::read(bytes, &other, &ps, &err)) {
            notice(window(), tr("Compare"), err.isEmpty() ? tr("That file could not be read.") : err, QStringLiteral("compare"));
            return;
        }
    } else if (suffix == QLatin1String("html") || suffix == QLatin1String("htm")) {
        other.setHtml(QString::fromUtf8(bytes));
    } else {
        other.setPlainText(QString::fromUtf8(bytes));
    }
    auto paragraphs = [](QTextDocument *doc) {
        QStringList out;
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
            if (!b.text().trimmed().isEmpty()) out << b.text().trimmed();
        return out;
    };
    const QStringList a = paragraphs(d->view()->edit()->document()), b = paragraphs(&other);
    if (qint64(a.size()) * b.size() > 6000000) {
        notice(window(), tr("Compare"), tr("These documents are too long to compare."), QStringLiteral("compare"));
        return;
    }
    // longest common subsequence of paragraphs
    QVector<QVector<int>> lcs(a.size() + 1, QVector<int>(b.size() + 1, 0));
    for (int i = a.size() - 1; i >= 0; --i)
        for (int j = b.size() - 1; j >= 0; --j) lcs[i][j] = a[i] == b[j] ? lcs[i + 1][j + 1] + 1 : qMax(lcs[i + 1][j], lcs[i][j + 1]);
    QString html;
    int removed = 0, added = 0, i = 0, j = 0;
    while (i < a.size() || j < b.size()) {
        if (i < a.size() && j < b.size() && a[i] == b[j]) {
            html += QStringLiteral("<p>%1</p>").arg(a[i].toHtmlEscaped());
            ++i;
            ++j;
        } else if (j >= b.size() || (i < a.size() && lcs[i + 1][j] >= lcs[i][j + 1])) {
            html += QStringLiteral("<p style=\"background:#FFE3E3;color:#9C1C1C;\"><s>%1</s></p>").arg(a[i].toHtmlEscaped());
            ++i;
            ++removed;
        } else {
            html += QStringLiteral("<p style=\"background:#E1F7E8;color:#0F6B3A;\">%1</p>").arg(b[j].toHtmlEscaped());
            ++j;
            ++added;
        }
    }
    ThemedDialog dlg(window(), tr("Compare documents"), tr("Red: only in this document (%1). Green: only in %2 (%3).").arg(removed).arg(QFileInfo(path).fileName()).arg(added), QStringLiteral("compare"));
    auto *view = new QTextBrowser(&dlg);
    view->setHtml(html);
    view->setMinimumSize(560, 320);
    dlg.content()->addWidget(view);
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

// ================================================================== mail merge

void WordWorkspace::mergeLoadCsv()
{
    const QString path = QFileDialog::getOpenFileName(window(), tr("Choose a recipient list"), QString(), tr("Lists (*.csv *.txt *.tsv)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        notice(window(), tr("Recipients"), tr("That file could not be opened."), QStringLiteral("users"));
        return;
    }
    const QList<QStringList> rows = parseCsv(QString::fromUtf8(f.readAll()));
    if (rows.size() < 2) {
        notice(window(), tr("Recipients"), tr("The list needs a first row with column names and at least one person below it."), QStringLiteral("users"));
        return;
    }
    m_mergeHeaders = rows.first();
    m_mergeRows = rows.mid(1);
    notice(window(), tr("Recipients"), tr("Loaded %n recipient(s) with the columns: %1.", "", int(m_mergeRows.size())).arg(m_mergeHeaders.join(QStringLiteral(", "))), QStringLiteral("users"));
}

void WordWorkspace::mergeTypeList()
{
    ThemedDialog dlg(window(), tr("Recipient list"), tr("The first line holds the column names; every line after it is one person. Separate the values with commas."), QStringLiteral("users"));
    auto *edit = new QPlainTextEdit(&dlg);
    edit->setMinimumSize(520, 220);
    edit->setPlainText(m_mergeHeaders.isEmpty() ? QStringLiteral("Name, Address, City\nAda Lovelace, 12 Analytical Way, London\nAlan Turing, 1 Bombe Road, Cambridge") : csvText(m_mergeHeaders, m_mergeRows));
    dlg.content()->addWidget(edit);
    dlg.addOkCancel(tr("Save list"));
    if (dlg.exec() != QDialog::Accepted) return;
    const QList<QStringList> rows = parseCsv(edit->toPlainText());
    if (rows.size() < 2) {
        notice(window(), tr("Recipients"), tr("The list needs a line with column names and at least one person."), QStringLiteral("users"));
        return;
    }
    m_mergeHeaders = rows.first();
    m_mergeRows = rows.mid(1);
}

void WordWorkspace::mergeInsertField()
{
    auto *d = wordDoc();
    if (!d) return;
    if (m_mergeHeaders.isEmpty()) {
        notice(window(), tr("Merge fields"), tr("Choose your recipients first (Mailings → Select recipients)."), QStringLiteral("braces"));
        return;
    }
    ThemedDialog dlg(window(), tr("Insert merge field"), tr("Each field is replaced by the recipient's value when you merge."), QStringLiteral("braces"));
    auto *list = new QListWidget(&dlg);
    list->addItems(m_mergeHeaders);
    list->setCurrentRow(0);
    list->setMinimumHeight(160);
    dlg.content()->addWidget(list);
    dlg.addButton(tr("Insert"), [&] { if (list->currentItem()) d->insertSymbol(QStringLiteral("«%1»").arg(list->currentItem()->text())); }, true);
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::mergeAddressBlock()
{
    auto *d = wordDoc();
    if (!d) return;
    if (m_mergeHeaders.isEmpty()) {
        notice(window(), tr("Address block"), tr("Choose your recipients first (Mailings → Select recipients)."), QStringLiteral("contact"));
        return;
    }
    QStringList lines;
    for (const char *wanted : { "Name", "FirstName", "LastName", "Address", "Street", "City", "State", "Zip", "Postal", "Country" })
        for (const QString &h : std::as_const(m_mergeHeaders))
            if (h.compare(QString::fromLatin1(wanted), Qt::CaseInsensitive) == 0 && !lines.contains(QStringLiteral("«%1»").arg(h))) lines << QStringLiteral("«%1»").arg(h);
    if (lines.isEmpty()) lines << QStringLiteral("«%1»").arg(m_mergeHeaders.first());
    d->insertParagraphs(lines, false);
}

void WordWorkspace::mergeGreeting()
{
    auto *d = wordDoc();
    if (!d) return;
    if (m_mergeHeaders.isEmpty()) {
        notice(window(), tr("Greeting line"), tr("Choose your recipients first (Mailings → Select recipients)."), QStringLiteral("smile"));
        return;
    }
    QString field = m_mergeHeaders.first();
    for (const QString &h : std::as_const(m_mergeHeaders))
        if (h.compare(QStringLiteral("FirstName"), Qt::CaseInsensitive) == 0 || h.compare(QStringLiteral("First Name"), Qt::CaseInsensitive) == 0 || h.compare(QStringLiteral("Name"), Qt::CaseInsensitive) == 0) {
            field = h;
            break;
        }
    d->insertParagraphs({ tr("Dear «%1»,").arg(field) }, false);
}

void WordWorkspace::mergePreview()
{
    auto *d = wordDoc();
    if (!d) return;
    if (m_mergeRows.isEmpty()) {
        notice(window(), tr("Preview results"), tr("Choose your recipients first (Mailings → Select recipients)."), QStringLiteral("eye"));
        return;
    }
    const QString html = d->view()->edit()->document()->toHtml();
    int index = 0;
    ThemedDialog dlg(window(), tr("Preview results"), QString(), QStringLiteral("eye"));
    auto *info = new QLabel(&dlg);
    auto *view = new QTextBrowser(&dlg);
    view->setMinimumSize(560, 340);
    dlg.content()->addWidget(info);
    dlg.content()->addWidget(view);
    auto show = [&] {
        info->setText(tr("Recipient %1 of %2").arg(index + 1).arg(m_mergeRows.size()));
        view->setHtml(mergeHtml(html, m_mergeHeaders, m_mergeRows[index]));
    };
    show();
    dlg.addButton(tr("Previous"), [&] { index = (index + int(m_mergeRows.size()) - 1) % int(m_mergeRows.size()); show(); });
    dlg.addButton(tr("Next"), [&] { index = (index + 1) % int(m_mergeRows.size()); show(); });
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::mergeCheck()
{
    auto *d = wordDoc();
    if (!d) return;
    const QString text = d->view()->edit()->toPlainText();
    QStringList problems;
    const QRegularExpression field(QStringLiteral("«([^»]+)»"));
    QRegularExpressionMatchIterator it = field.globalMatch(text);
    QStringList used;
    while (it.hasNext()) {
        const QString name = it.next().captured(1);
        if (!used.contains(name)) used << name;
    }
    for (const QString &u : std::as_const(used))
        if (!m_mergeHeaders.contains(u)) problems << tr("The field “%1” does not match any column of the recipient list.").arg(u);
    if (m_mergeHeaders.isEmpty()) problems << tr("No recipient list has been chosen yet.");
    if (used.isEmpty()) problems << tr("The document does not contain any merge fields yet.");
    for (int r = 0; r < m_mergeRows.size(); ++r)
        for (const QString &u : std::as_const(used)) {
            const int col = int(m_mergeHeaders.indexOf(u));
            if (col >= 0 && (col >= m_mergeRows[r].size() || m_mergeRows[r][col].isEmpty())) problems << tr("Recipient %1 has no value for “%2”.").arg(r + 1).arg(u);
        }
    ThemedDialog dlg(window(), tr("Check for errors"), problems.isEmpty() ? tr("Everything is ready to merge.") : tr("Fix these before you merge."), QStringLiteral("alert"));
    if (!problems.isEmpty()) {
        auto *list = new QListWidget(&dlg);
        list->addItems(problems.mid(0, 50));
        list->setMinimumHeight(160);
        dlg.content()->addWidget(list);
    }
    dlg.addCloseButton(tr("Close"));
    dlg.exec();
}

void WordWorkspace::mergeFinish(bool print)
{
    auto *d = wordDoc();
    if (!d) return;
    if (m_mergeRows.isEmpty()) {
        notice(window(), tr("Finish & merge"), tr("Choose your recipients first (Mailings → Select recipients)."), QStringLiteral("send"));
        return;
    }
    const QString html = d->view()->edit()->document()->toHtml();
    const int bodyStart = html.indexOf(QRegularExpression(QStringLiteral("<body[^>]*>")));
    const QString head = bodyStart >= 0 ? html.left(html.indexOf(QLatin1Char('>'), bodyStart) + 1) : QStringLiteral("<html><body>");
    const QString body = bodyOf(html);
    QString merged = head;
    for (int r = 0; r < m_mergeRows.size(); ++r) {
        if (r > 0) merged += QStringLiteral("<p style=\"margin:0;page-break-before:always;\"></p>");
        merged += mergeHtml(body, m_mergeHeaders, m_mergeRows[r]);
    }
    merged += QStringLiteral("</body></html>");
    const PageSetup ps = d->pageSetup();
    newDocument();
    if (auto *nd = wordDoc()) {
        nd->view()->edit()->setHtml(merged);
        nd->setPageSetup(ps);
        nd->view()->edit()->document()->setModified(true);
        if (print) nd->printViaPdf();
    }
}

// ================================================================== read aloud, themes and colours

void WordWorkspace::readAloud()
{
    auto *d = wordDoc();
    if (!d) return;
    QString text = d->view()->edit()->textCursor().selectedText();
    text.replace(QChar(0x2029), QLatin1Char('\n'));
    const bool selection = !text.trimmed().isEmpty();
    if (!selection) text = d->view()->edit()->toPlainText();
    if (text.trimmed().isEmpty()) {
        notice(window(), tr("Read aloud"), tr("There is no text to read yet."), QStringLiteral("volume"));
        return;
    }
#ifdef Q_OS_WIN
    const QString path = QDir::temp().filePath(QStringLiteral("MyOpenSpace-speech.txt"));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write("\xEF\xBB\xBF"); // UTF-8 byte order mark so PowerShell reads accents correctly
    f.write(text.toUtf8());
    f.close();
    QProcess speech;
    speech.start(QStringLiteral("powershell"),
                 { QStringLiteral("-NoProfile"), QStringLiteral("-WindowStyle"), QStringLiteral("Hidden"), QStringLiteral("-Command"),
                   QStringLiteral("Add-Type -AssemblyName System.Speech; $s = New-Object System.Speech.Synthesis.SpeechSynthesizer; $s.Speak((Get-Content -Raw -Encoding UTF8 -LiteralPath '%1'))").arg(path) });
    ThemedDialog dlg(window(), tr("Read aloud"), selection ? tr("Reading the selected text…") : tr("Reading the whole document…"), QStringLiteral("volume"));
    auto *body = new QLabel(tr("The text is being read with the voice installed in Windows. Press Stop to end it."), &dlg);
    body->setWordWrap(true);
    dlg.content()->addWidget(body);
    connect(&speech, &QProcess::finished, &dlg, [&dlg] { dlg.accept(); });
    dlg.addButton(tr("Stop"), [&dlg] { dlg.accept(); }, true);
    dlg.exec();
    if (speech.state() != QProcess::NotRunning) {
        speech.kill();
        speech.waitForFinished(2000);
    }
    QFile::remove(path);
#else
    notice(window(), tr("Read aloud"), tr("Read aloud uses the voices installed in Windows, so it is only available on Windows for now."), QStringLiteral("volume"));
#endif
}

namespace {
struct ColorScheme { const char *name; const char *h1, *h2, *h3; };
const ColorScheme kSchemes[] = { { "Blue", "#1F3A8A", "#2F4FD8", "#4F6BED" }, { "Green", "#14633F", "#1F9D6B", "#2FC48D" }, { "Orange", "#9A4A12", "#E8702A", "#FF8A4C" },
                                 { "Purple", "#4A2A7A", "#7B4BC4", "#9B59B6" }, { "Gray", "#1F2937", "#4B5563", "#6B7280" }, { "Red", "#8B1A1F", "#C93A3F", "#E5484D" } };
} // namespace

void WordWorkspace::colorsDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    ThemedDialog dlg(window(), tr("Colors"), tr("Changes the colour of Heading 1, 2 and 3 in the whole document."), QStringLiteral("palette"));
    auto *list = new QListWidget(&dlg);
    list->setMinimumHeight(190);
    for (const ColorScheme &s : kSchemes) {
        auto *item = new QListWidgetItem(tr(s.name), list);
        QPixmap swatch(60, 18);
        swatch.fill(Qt::transparent);
        QPainter p(&swatch);
        const char *cols[] = { s.h1, s.h2, s.h3 };
        for (int i = 0; i < 3; ++i) p.fillRect(i * 20, 0, 20, 18, QColor(QLatin1String(cols[i])));
        p.end();
        item->setIcon(QIcon(swatch));
    }
    list->setCurrentRow(0);
    dlg.content()->addWidget(list);
    dlg.addOkCancel(tr("Apply"));
    if (dlg.exec() != QDialog::Accepted || list->currentRow() < 0) return;
    const ColorScheme &s = kSchemes[list->currentRow()];
    d->applyHeadingColors(QColor(QLatin1String(s.h1)), QColor(QLatin1String(s.h2)), QColor(QLatin1String(s.h3)));
}

void WordWorkspace::themesDialog()
{
    auto *d = wordDoc();
    if (!d) return;
    struct Theme { const char *name, *font; int scheme, spacing; };
    static const Theme themes[] = { { "Office (Calibri, blue)", "Calibri", 0, 0 }, { "Modern (Segoe UI, green, relaxed)", "Segoe UI", 1, 2 },
                                    { "Classic (Times New Roman, gray, compact)", "Times New Roman", 4, 1 }, { "Elegant (Georgia, purple, open)", "Georgia", 3, 3 },
                                    { "Bold (Arial, orange)", "Arial", 2, 0 } };
    ThemedDialog dlg(window(), tr("Themes"), tr("A theme sets the font, the heading colours and the paragraph spacing together."), QStringLiteral("palette"));
    auto *list = new QListWidget(&dlg);
    list->setMinimumHeight(170);
    for (const Theme &t : themes) list->addItem(tr(t.name));
    list->setCurrentRow(0);
    dlg.content()->addWidget(list);
    dlg.addOkCancel(tr("Apply"));
    if (dlg.exec() != QDialog::Accepted || list->currentRow() < 0) return;
    const Theme &t = themes[list->currentRow()];
    const ColorScheme &s = kSchemes[t.scheme];
    d->setDocumentFont(QString::fromLatin1(t.font));
    d->applyHeadingColors(QColor(QLatin1String(s.h1)), QColor(QLatin1String(s.h2)), QColor(QLatin1String(s.h3)));
    d->applySpacingPreset(t.spacing);
}
