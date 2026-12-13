#include "stylegallery.h"

#include <QEvent>
#include <QMouseEvent>
#include <QPainter>

#include "core/designtokens.h"
#include "core/thememanager.h"

namespace {
constexpr int kCols = 3;
constexpr int kRows = 2;
constexpr int kCardW = 86;
constexpr int kCardH = 34;
constexpr int kGap = 4;
}

StyleGallery::StyleGallery(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName(tr("Styles"));
    setFixedSize(sizeHint());
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

QSize StyleGallery::sizeHint() const
{
    return { kCols * kCardW + (kCols - 1) * kGap, kRows * kCardH + (kRows - 1) * kGap };
}

void StyleGallery::setCurrentIndex(int index)
{
    if (index == m_current) return;
    m_current = index;
    update();
}

QRectF StyleGallery::cardRect(int i) const
{
    return QRectF((i % kCols) * (kCardW + kGap), (i / kCols) * (kCardH + kGap), kCardW, kCardH);
}

int StyleGallery::indexAt(const QPointF &p) const
{
    for (int i = 0; i < kCols * kRows; ++i)
        if (cardRect(i).contains(p)) return i;
    return -1;
}

void StyleGallery::paintEvent(QPaintEvent *)
{
    const auto &theme = ThemeManager::instance();
    const Palette &pal = theme.palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool on = isEnabled();

    struct Look { const char *label; qreal pt; QFont::Weight weight; bool italic; };
    const Look looks[] = { { "Normal", 10.5, QFont::Normal, false },    { "Title", 14, QFont::Bold, false },
                           { "Heading 1", 12, QFont::Bold, false },     { "Heading 2", 11, QFont::Bold, false },
                           { "Heading 3", 10.5, QFont::DemiBold, false }, { "Quote", 10.5, QFont::Normal, true } };

    for (int i = 0; i < kCols * kRows; ++i) {
        const QRectF r = cardRect(i).adjusted(0.5, 0.5, -0.5, -0.5);
        const bool cur = i == m_current;
        QColor fill = pal.surface;
        if (on && i == m_hover && !cur) fill = pal.surfaceHover;
        if (cur) fill = Design::mix(pal.surface, pal.accent, 0.12);
        p.setBrush(fill);
        p.setPen(QPen(cur ? pal.accent : pal.border, cur ? 1.6 : 1));
        p.drawRoundedRect(r, 6, 6);

        QFont f = theme.uiFont(looks[i].pt, looks[i].weight);
        f.setItalic(looks[i].italic);
        p.setFont(f);
        QColor ink = (i >= 2 && i <= 4) ? pal.accentDeep : (i == 5 ? pal.textSecondary : pal.text);
        if (!on) ink = pal.textSecondary;
        p.setPen(ink);
        const QString text = p.fontMetrics().elidedText(tr(looks[i].label), Qt::ElideRight, int(r.width()) - 10);
        p.drawText(r, Qt::AlignCenter, text);
    }
}

void StyleGallery::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton || !isEnabled()) return;
    const int i = indexAt(e->position());
    if (i < 0) return;
    m_current = i;
    update();
    emit activated(i);
}

void StyleGallery::mouseMoveEvent(QMouseEvent *e)
{
    const int i = indexAt(e->position());
    if (i != m_hover) {
        m_hover = i;
        update();
    }
}

void StyleGallery::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}

void StyleGallery::changeEvent(QEvent *e)
{
    if (e->type() == QEvent::EnabledChange) update();
    QWidget::changeEvent(e);
}
