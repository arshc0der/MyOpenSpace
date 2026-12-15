#include "pdfexport.h"

#include <QAbstractTextDocumentLayout>
#include <QFile>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QTextDocument>
#include <memory>

namespace PdfExport {

bool write(const QTextDocument *src, const PageSetup &ps, const QString &path, QString *error)
{
    std::unique_ptr<QTextDocument> doc(src->clone());
    QPdfWriter pdf(path);
    pdf.setResolution(96); // device pixels == on-screen pixels, so layout matches the editor exactly
    pdf.setPageSize(QPageSize(QSizeF(ps.widthMm, ps.heightMm), QPageSize::Millimeter));
    pdf.setPageOrientation(ps.landscape ? QPageLayout::Landscape : QPageLayout::Portrait);
    pdf.setPageMargins(QMarginsF(0, 0, 0, 0), QPageLayout::Millimeter);
    pdf.setCreator(QStringLiteral("MyOpenSpace MyWord"));

    const QSizeF content = ps.contentSizePx();
    const QMarginsF m = ps.marginsPx();
    doc->setDocumentMargin(0); // margins are applied by the page setup, not by the document
    doc->documentLayout()->setPaintDevice(&pdf);
    doc->setPageSize(content);

    QPainter p;
    if (!p.begin(&pdf)) { if (error) *error = QObject::tr("Cannot write %1").arg(path); return false; }
    const int pages = qMax(1, doc->pageCount());
    for (int i = 0; i < pages; ++i) {
        if (i > 0) pdf.newPage();
        if (ps.pageColor != QColor(Qt::white)) p.fillRect(QRectF(QPointF(0, 0), ps.pageSizePx()), ps.pageColor);
        if (!ps.watermarkText.isEmpty()) {
            p.save();
            const QSizeF pg = ps.pageSizePx();
            p.setClipRect(QRectF(QPointF(0, 0), pg));
            p.translate(pg.width() / 2, pg.height() / 2);
            if (ps.watermarkDiagonal) p.rotate(-45);
            QFont wf(QStringLiteral("Arial"));
            wf.setBold(true);
            wf.setPixelSize(qMax(8, int(ps.watermarkSize * 4.0 / 3.0)));
            p.setFont(wf);
            QColor wc = ps.watermarkColor;
            wc.setAlpha(110);
            p.setPen(wc);
            p.drawText(QRectF(-pg.width(), -300, pg.width() * 2, 600), Qt::AlignCenter, ps.watermarkText);
            p.restore();
        }
        if (ps.pageBorder) {
            p.setPen(QPen(ps.pageBorderColor, ps.pageBorderWidth));
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(QPointF(0, 0), ps.pageSizePx()).adjusted(m.left() * 0.5, m.top() * 0.5, -m.right() * 0.5, -m.bottom() * 0.5));
        }
        p.save();
        p.translate(m.left(), m.top() - i * content.height());
        const QRectF clip(0, i * content.height(), content.width(), content.height());
        p.setClipRect(clip);
        doc->drawContents(&p, clip);
        p.restore();
        if (ps.pageNumbers) {
            p.setPen(QColor(90, 90, 90));
            p.setFont(QFont(QStringLiteral("Arial"), 9));
            p.drawText(QRectF(m.left(), ps.pageSizePx().height() - m.bottom() * 0.7, content.width(), 20),
                       (ps.footerText.isEmpty() ? Qt::AlignHCenter : Qt::AlignRight) | Qt::AlignTop, QString::number(i + 1));
        }
        if (!ps.headerText.isEmpty() || !ps.footerText.isEmpty()) {
            auto expand = [&](QString t) {
                t.replace(QLatin1String("{pages}"), QString::number(pages));
                t.replace(QLatin1String("{page}"), QString::number(i + 1));
                return t;
            };
            p.setPen(QColor(90, 90, 90));
            p.setFont(QFont(QStringLiteral("Arial"), 9));
            if (!ps.headerText.isEmpty())
                p.drawText(QRectF(m.left(), m.top() * 0.2, content.width(), m.top() * 0.6), Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap, expand(ps.headerText));
            if (!ps.footerText.isEmpty())
                p.drawText(QRectF(m.left(), ps.pageSizePx().height() - m.bottom() * 0.8, content.width(), m.bottom() * 0.6), Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap, expand(ps.footerText));
        }
    }
    p.end();
    return QFile::exists(path);
}

}
