#pragma once
#include <QWidget>

// Office-style gallery of paragraph styles with a live preview of each one. Click a card to apply the style.
// The indices match WordDocument::applyStyle: 0 Normal, 1 Title, 2 Heading 1, 3 Heading 2, 4 Heading 3, 5 Quote.
class StyleGallery : public QWidget
{
    Q_OBJECT
public:
    explicit StyleGallery(QWidget *parent = nullptr);
    void setCurrentIndex(int index);
    int currentIndex() const { return m_current; }
    QSize sizeHint() const override;

signals:
    void activated(int index);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;
    void changeEvent(QEvent *e) override;

private:
    QRectF cardRect(int i) const;
    int indexAt(const QPointF &p) const;

    int m_current = 0;
    int m_hover = -1;
};
