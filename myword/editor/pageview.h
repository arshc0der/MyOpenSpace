#pragma once
#include <QGraphicsView>

#include "myword/document/pagesetup.h"

class QGraphicsProxyWidget;
class QTextEdit;

// Paper-style canvas: a QTextEdit embedded in a zoomable QGraphicsView, drawn as a white sheet with
// a soft shadow on a grey desk. The text is paginated: every page is a separate white sheet with a gap between
// sheets, and page breaks (Ctrl+Enter) start a new sheet.
class PageView : public QGraphicsView
{
    Q_OBJECT
public:
    explicit PageView(QWidget *parent = nullptr);
    QTextEdit *edit() const { return m_edit; }
    void setPageSetup(const PageSetup &ps);
    const PageSetup &pageSetup() const { return m_ps; }
    qreal zoom() const { return m_zoom; }
    void setZoom(qreal z);
    void fitWidth();
    void setGridlines(bool on);
    bool gridlines() const { return m_grid; }
    void fitPages(int across, bool wholePage); // zoom so that `across` pages fit side by side (optionally the whole height too)
    int pageCount() const;
    qreal pageStep() const { return m_pageStep; } // distance between the tops of two pages
    int pageOfCursor() const;
    void ensureCursorVisible();
    void setTypewriter(bool on) { m_typewriter = on; }
    bool typewriter() const { return m_typewriter; }
    void focusEditor();

signals:
    void zoomChanged(qreal zoom);

protected:
    void resizeEvent(QResizeEvent *e) override;
    void drawBackground(QPainter *p, const QRectF &rect) override;
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    void relayout();
    QTextEdit *m_edit;
    QGraphicsProxyWidget *m_proxy;
    PageSetup m_ps;
    qreal m_zoom = 1.0;
    QRectF m_sheet;
    qreal m_pageStep = 1000; // distance between the tops of two consecutive pages
    int m_pages = 1;
    bool m_grid = false;
    bool m_inLayout = false;
    bool m_typewriter = false; // keep the caret line vertically centred while typing
};
