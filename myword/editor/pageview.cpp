#include "pageview.h"

#include <QAbstractTextDocumentLayout>
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QPainter>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextLayout>
#include <QTextDocument>
#include <QTextEdit>
#include <QWheelEvent>
#include <cmath>

#include "core/thememanager.h"

namespace {
// QAbstractScrollArea::setViewportMargins is protected; this thin subclass exposes it. It also keeps the document paginated.
class PageEdit : public QTextEdit
{
public:
    using QTextEdit::QTextEdit;
    void setPageMargins(int l, int t, int r, int b) { setViewportMargins(l, t, r, b); }
    // QTextEdit resets the document page height to "unlimited" every time it is resized, which would switch pagination off.
    // The size is therefore remembered and re-applied after every resize.
    void setPagination(const QSizeF &s)
    {
        m_pageSize = s;
        if (document()->pageSize() != s) document()->setPageSize(s);
    }

protected:
    void resizeEvent(QResizeEvent *e) override
    {
        QTextEdit::resizeEvent(e);
        if (m_pageSize.isValid() && document()->pageSize() != m_pageSize) document()->setPageSize(m_pageSize);
    }

private:
    QSizeF m_pageSize;
};
constexpr qreal kPageGap = 24.0; // grey desk visible between two pages (px)
}

PageView::PageView(QWidget *parent) : QGraphicsView(parent)
{
    setScene(new QGraphicsScene(this));
    setFrameShape(QFrame::NoFrame);
    setRenderHint(QPainter::TextAntialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setAccessibleName(tr("Document page"));

    m_edit = new PageEdit;
    m_edit->document()->setDocumentMargin(0); // page margins come only from the page setup
    connect(m_edit->document(), &QTextDocument::contentsChanged, this, [this] { if (m_ps.lineNumbers) viewport()->update(); });
    m_edit->setFrameStyle(QFrame::NoFrame);
    m_edit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_edit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_edit->setAcceptRichText(true);
    QPalette pal = m_edit->palette(); // the page is always white, independent of the UI theme
    for (auto g : { QPalette::Active, QPalette::Inactive, QPalette::Disabled }) {
        pal.setColor(g, QPalette::Base, Qt::transparent); // white sheets are painted by PageView::drawBackground
        pal.setColor(g, QPalette::Window, Qt::transparent);
        pal.setColor(g, QPalette::Text, QColor("#1B1E27"));
    }
    pal.setColor(QPalette::Highlight, ThemeManager::instance().palette().accent);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    m_edit->setPalette(pal);
    m_edit->setAutoFillBackground(false);
    m_edit->viewport()->setAutoFillBackground(false);
    m_edit->viewport()->installEventFilter(this);

    m_proxy = scene()->addWidget(m_edit);
    m_proxy->setCacheMode(QGraphicsItem::NoCache);
    m_proxy->setPos(0, 0);

    connect(m_edit->document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this, [this] { relayout(); });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] { viewport()->update(); });
    relayout();
}

void PageView::setPageSetup(const PageSetup &ps) { m_ps = ps; relayout(); viewport()->update(); }

void PageView::relayout()
{
    if (m_inLayout) return;
    m_inLayout = true;
    const QSizeF page = m_ps.pageSizePx();
    const QMarginsF m = m_ps.marginsPx();
    const qreal contentH = qMax(50.0, page.height() - m.top() - m.bottom());
    const qreal textW = qMax(50.0, page.width() - m.left() - m.right());
    // The text document is laid out in pages of height m_pageStep. A QTextDocument only has one (uniform) margin, so it is
    // chosen such that the unused space between two pages' text (2 * d) equals top margin + bottom margin + the visible gap.
    const qreal d = (m.top() + m.bottom() + kPageGap) / 2.0;
    m_pageStep = contentH + 2 * d;
    QTextDocument *doc = m_edit->document();
    if (!qFuzzyCompare(doc->documentMargin() + 1.0, d + 1.0)) {
        const bool wasModified = doc->isModified();
        doc->setDocumentMargin(d);
        if (!wasModified) doc->setModified(false);
    }
    auto *pe = static_cast<PageEdit *>(m_edit);
    pe->setPageMargins(0, 0, 0, 0);
    const int w = qRound(textW + 2 * d);
    m_edit->setFixedWidth(w);
    pe->setPagination(QSizeF(w, m_pageStep)); // makes the layout paginate, so page breaks (Ctrl+Enter) work
    const qreal docH = doc->size().height();
    m_pages = qMax(1, int(std::ceil(docH / m_pageStep - 0.001)));
    const int h = qRound(qMax(m_pages * m_pageStep, (m_pages - 1) * m_pageStep + d - m.top() + page.height()) + 2);
    m_edit->setFixedHeight(h);
    m_proxy->resize(w, h);
    m_proxy->setPos(m.left() - d, m.top() - d); // so that text starts exactly at the page margin of sheet 1
    m_sheet = QRectF(0, 0, page.width(), (m_pages - 1) * m_pageStep + page.height());
    scene()->setSceneRect(m_sheet.adjusted(-48, -32, 48, 32));
    m_inLayout = false;
}

void PageView::setZoom(qreal z)
{
    z = qBound(0.25, z, 4.0);
    if (qFuzzyCompare(z, m_zoom)) return;
    m_zoom = z;
    resetTransform();
    scale(z, z);
    emit zoomChanged(z);
}

void PageView::fitWidth()
{
    setZoom((viewport()->width() - 64) / m_ps.pageSizePx().width());
}

int PageView::pageCount() const { return qMax(1, m_pages); }

int PageView::pageOfCursor() const
{
    const qreal y = m_edit->cursorRect().top();
    return qBound(1, int(y / qMax(1.0, m_pageStep)) + 1, pageCount());
}

void PageView::ensureCursorVisible()
{
    const QRect cr = m_edit->cursorRect();
    const QPoint tl = m_edit->viewport()->mapTo(m_edit, cr.topLeft());
    const QRectF sr = m_proxy->mapToScene(QRectF(tl, QSizeF(cr.size()))).boundingRect();
    if (m_typewriter) { centerOn(QPointF(mapToScene(viewport()->rect().center()).x(), sr.center().y())); return; }
    ensureVisible(sr, 24, 80);
}

void PageView::focusEditor()
{
    m_proxy->setFocus();
    m_edit->setFocus();
}

void PageView::resizeEvent(QResizeEvent *e) { QGraphicsView::resizeEvent(e); }

void PageView::drawBackground(QPainter *p, const QRectF &rect)
{
    const Palette &pal = ThemeManager::instance().palette();
    p->fillRect(rect, pal.canvas);
    p->setRenderHint(QPainter::Antialiasing);
    const QSizeF page = m_ps.pageSizePx();
    for (int k = 0; k < m_pages; ++k) { // every page is its own white sheet; the desk shows between them
        const QRectF sheet(0, k * m_pageStep, page.width(), page.height());
        if (sheet.bottom() + 12 < rect.top() || sheet.top() - 12 > rect.bottom()) continue;
        p->setPen(Qt::NoPen);
        for (int i = 10; i >= 1; --i) { // layered rects approximate a blurred shadow without an offscreen pass
            p->setBrush(QColor(0, 0, 0, ThemeManager::instance().isDark() ? 16 : 7));
            p->drawRoundedRect(sheet.adjusted(-i, -i + 4, i, i + 4), 3 + i, 3 + i);
        }
        p->setBrush(m_ps.pageColor);
        p->drawRect(sheet);

        if (!m_ps.watermarkText.isEmpty()) { // watermark behind the text
            p->save();
            p->setClipRect(sheet);
            p->translate(sheet.center());
            if (m_ps.watermarkDiagonal) p->rotate(-45);
            QFont wf(QStringLiteral("Arial"));
            wf.setBold(true);
            wf.setPixelSize(qMax(8, int(m_ps.watermarkSize * 4.0 / 3.0)));
            p->setFont(wf);
            QColor wc = m_ps.watermarkColor;
            wc.setAlpha(110);
            p->setPen(wc);
            p->drawText(QRectF(-page.width(), -300, page.width() * 2, 600), Qt::AlignCenter, m_ps.watermarkText);
            p->restore();
        }
        if (m_grid) { // gridlines to line objects up
            p->setPen(QPen(QColor(0, 0, 0, 28), 0));
            for (qreal gx = 24; gx < sheet.width(); gx += 24) p->drawLine(QPointF(sheet.left() + gx, sheet.top()), QPointF(sheet.left() + gx, sheet.bottom()));
            for (qreal gy = 24; gy < sheet.height(); gy += 24) p->drawLine(QPointF(sheet.left(), sheet.top() + gy), QPointF(sheet.right(), sheet.top() + gy));
        }
        if (m_ps.pageBorder) {
            const QMarginsF bm = m_ps.marginsPx();
            p->setPen(QPen(m_ps.pageBorderColor, m_ps.pageBorderWidth));
            p->setBrush(Qt::NoBrush);
            p->drawRect(sheet.adjusted(bm.left() * 0.5, bm.top() * 0.5, -bm.right() * 0.5, -bm.bottom() * 0.5));
        }

        if (k == 0 && m_ps.lineNumbers) { // one number per line of text, counted through the whole document
            const QMarginsF lm = m_ps.marginsPx();
            QTextDocument *doc = m_edit->document();
            p->setPen(QColor(120, 120, 120));
            p->setFont(QFont(QStringLiteral("Arial"), 8));
            int number = 1;
            for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
                QTextLayout *lay = b.layout();
                if (!lay) continue;
                const QPointF origin = doc->documentLayout()->blockBoundingRect(b).topLeft() + m_proxy->pos();
                for (int li = 0; li < lay->lineCount(); ++li, ++number) {
                    const QRectF lr = lay->lineAt(li).rect().translated(origin);
                    if (lr.bottom() < rect.top() || lr.top() > rect.bottom()) continue;
                    p->drawText(QRectF(lm.left() - 52, lr.top(), 44, lr.height()), Qt::AlignRight | Qt::AlignVCenter, QString::number(number));
                }
            }
        }
        if (!m_ps.headerText.isEmpty() || !m_ps.footerText.isEmpty()) { // header and footer text in the page margins
            const QMarginsF mg = m_ps.marginsPx();
            const qreal textW = page.width() - mg.left() - mg.right();
            auto expand = [this, k](QString t) {
                t.replace(QLatin1String("{pages}"), QString::number(m_pages));
                t.replace(QLatin1String("{page}"), QString::number(k + 1));
                return t;
            };
            p->setPen(QColor(110, 110, 110));
            p->setFont(QFont(QStringLiteral("Arial"), 9));
            if (!m_ps.headerText.isEmpty())
                p->drawText(QRectF(mg.left(), sheet.top() + mg.top() * 0.2, textW, mg.top() * 0.6), Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap, expand(m_ps.headerText));
            if (!m_ps.footerText.isEmpty())
                p->drawText(QRectF(mg.left(), sheet.bottom() - mg.bottom() * 0.8, textW, mg.bottom() * 0.6), Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap, expand(m_ps.footerText));
        }
    }
}

bool PageView::eventFilter(QObject *o, QEvent *e)
{
    if (o == m_edit->viewport() && e->type() == QEvent::Wheel) {
        auto *we = static_cast<QWheelEvent *>(e);
        if (we->modifiers() & Qt::ControlModifier) setZoom(m_zoom * (we->angleDelta().y() > 0 ? 1.1 : 1 / 1.1));
        else verticalScrollBar()->setValue(verticalScrollBar()->value() - we->angleDelta().y());
        return true;
    }
    return QGraphicsView::eventFilter(o, e);
}

void PageView::fitPages(int across, bool wholePage)
{
    const QSizeF page = m_ps.pageSizePx();
    across = qMax(1, across);
    const qreal availW = qMax<qreal>(100, viewport()->width() - 80);
    const qreal availH = qMax<qreal>(100, viewport()->height() - 50);
    qreal z = availW / (page.width() * across + 24.0 * (across - 1));
    if (wholePage) z = qMin(z, availH / page.height());
    setZoom(qBound<qreal>(0.2, z, 4.0));
}

void PageView::setGridlines(bool on)
{
    m_grid = on;
    viewport()->update();
}
