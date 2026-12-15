#include "ribbon.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>
#include <QScrollArea>
#include <QScrollBar>
#include <QToolButton>
#include <QWheelEvent>
#include <QVBoxLayout>

#include "core/designtokens.h"
#include "core/thememanager.h"
#include "ui/widgets/fadestack.h"

// ---------------- RibbonGroup ----------------
RibbonGroup::RibbonGroup(const QString &title, QWidget *parent) : QWidget(parent), m_title(title)
{
    m_content = new QHBoxLayout(this);
    m_content->setContentsMargins(8, 4, 8, 20);
    m_content->setSpacing(2);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

RibbonButton *RibbonGroup::addLarge(QAction *action, QMenu *menu)
{
    auto *b = new RibbonButton(action, RibbonButton::Size::Large, this);
    if (menu) { b->setMenu(menu); b->setFixedSize(b->sizeHint()); }
    m_content->addWidget(b, 0, Qt::AlignTop);
    m_col = nullptr;
    return b;
}

void RibbonGroup::beginColumn()
{
    m_col = new QVBoxLayout;
    m_col->setContentsMargins(0, 0, 0, 0);
    m_col->setSpacing(2);
    m_col->addStretch(1);
    m_content->addLayout(m_col);
}

RibbonButton *RibbonGroup::addSmall(QAction *action, bool showText, QMenu *menu)
{
    if (!m_col) beginColumn();
    auto *b = new RibbonButton(action, showText ? RibbonButton::Size::Small : RibbonButton::Size::SmallIcon, this);
    if (menu) { b->setMenu(menu); b->setFixedSize(b->sizeHint()); }
    m_col->insertWidget(m_col->count() - 1, b, 0, Qt::AlignLeft);
    return b;
}

void RibbonGroup::addRow(const QList<QWidget *> &widgets)
{
    if (!m_col) beginColumn();
    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(2);
    for (QWidget *w : widgets) row->addWidget(w);
    row->addStretch(1);
    m_col->insertLayout(m_col->count() - 1, row);
}

void RibbonGroup::addWidget(QWidget *w)
{
    if (!m_col) beginColumn();
    m_col->insertWidget(m_col->count() - 1, w, 0, Qt::AlignLeft);
}

void RibbonGroup::paintEvent(QPaintEvent *)
{
    const auto &theme = ThemeManager::instance();
    const Palette &pal = theme.palette();
    QPainter p(this);
    p.setPen(pal.border);
    p.drawLine(width() - 1, 8, width() - 1, height() - 8);
    p.setPen(pal.textSecondary);
    p.setFont(theme.uiFont(Design::Type::caption - 0.5));
    p.drawText(QRectF(0, height() - 19, width(), 16), Qt::AlignHCenter | Qt::AlignVCenter, m_title);
}

// ---------------- RibbonPage ----------------
// Wraps a ribbon page so that a page wider than the window scrolls sideways (mouse wheel or the edge arrows)
// instead of forcing the window to grow.
class RibbonScroll : public QScrollArea
{
public:
    explicit RibbonScroll(QWidget *parent) : QScrollArea(parent)
    {
        setFrameShape(QFrame::NoFrame);
        setWidgetResizable(true);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        viewport()->setAutoFillBackground(false);
        setAutoFillBackground(false);
        m_left = makeArrow(QStringLiteral("‹"), -1);
        m_right = makeArrow(QStringLiteral("›"), 1);
        connect(horizontalScrollBar(), &QScrollBar::rangeChanged, this, [this] { updateArrows(); });
        connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, [this] { updateArrows(); });
    }

protected:
    void wheelEvent(QWheelEvent *e) override
    {
        QScrollBar *bar = horizontalScrollBar();
        if (bar->maximum() == 0) { e->ignore(); return; }
        const int delta = e->angleDelta().x() != 0 ? e->angleDelta().x() : e->angleDelta().y();
        bar->setValue(bar->value() - delta);
        e->accept();
    }
    void resizeEvent(QResizeEvent *e) override
    {
        QScrollArea::resizeEvent(e);
        updateArrows();
    }

private:
    QToolButton *makeArrow(const QString &glyph, int dir)
    {
        auto *b = new QToolButton(this);
        b->setText(glyph);
        b->setAutoRaise(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedSize(18, 44);
        b->setFocusPolicy(Qt::NoFocus);
        b->hide();
        connect(b, &QToolButton::clicked, this, [this, dir] {
            auto *anim = new QPropertyAnimation(horizontalScrollBar(), "value", this);
            anim->setDuration(180);
            anim->setStartValue(horizontalScrollBar()->value());
            anim->setEndValue(horizontalScrollBar()->value() + dir * 260);
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        });
        return b;
    }
    void updateArrows()
    {
        const Palette &pal = ThemeManager::instance().palette();
        const QString css = QStringLiteral("QToolButton{background:%1;border:1px solid %2;border-radius:6px;color:%3;font-size:16px;}"
                                           "QToolButton:hover{background:%4;}")
                                .arg(pal.surface.name(), pal.border.name(), pal.text.name(), pal.surfaceHover.name());
        m_left->setStyleSheet(css);
        m_right->setStyleSheet(css);
        QScrollBar *bar = horizontalScrollBar();
        m_left->setVisible(bar->value() > 0);
        m_right->setVisible(bar->value() < bar->maximum());
        m_left->move(2, (height() - m_left->height()) / 2);
        m_right->move(width() - m_right->width() - 2, (height() - m_right->height()) / 2);
        m_left->raise();
        m_right->raise();
    }
    QToolButton *m_left, *m_right;
};

RibbonPage::RibbonPage(QWidget *parent) : QWidget(parent)
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(6, 2, 6, 2);
    m_layout->setSpacing(0);
    m_layout->addStretch(1);
}

RibbonGroup *RibbonPage::addGroup(const QString &title)
{
    auto *g = new RibbonGroup(title, this);
    m_layout->insertWidget(m_layout->count() - 1, g);
    return g;
}

// ---------------- RibbonTabStrip ----------------
RibbonTabStrip::RibbonTabStrip(QWidget *parent) : QWidget(parent)
{
    setFixedHeight(34);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(tr("Ribbon tabs"));
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void RibbonTabStrip::addTab(const QString &title, bool primary) { m_tabs.append({ title, primary }); update(); }

QRectF RibbonTabStrip::tabRect(int i) const
{
    const QFontMetrics fm(ThemeManager::instance().uiFont(Design::Type::body, QFont::DemiBold));
    qreal x = 10;
    for (int k = 0; k < i; ++k) x += fm.horizontalAdvance(m_tabs[k].title) + 34;
    return QRectF(x, 3, fm.horizontalAdvance(m_tabs[i].title) + 30, height() - 3);
}

int RibbonTabStrip::indexAt(const QPointF &p) const
{
    for (int i = 0; i < m_tabs.size(); ++i) if (tabRect(i).contains(p)) return i;
    return -1;
}

void RibbonTabStrip::setCurrentIndex(int i)
{
    if (i < 0 || i >= m_tabs.size() || i == m_current) return;
    m_current = i;
    update();
    emit currentChanged(i);
}

void RibbonTabStrip::paintEvent(QPaintEvent *)
{
    const auto &theme = ThemeManager::instance();
    const Palette &pal = theme.palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < m_tabs.size(); ++i) {
        const QRectF r = tabRect(i);
        const bool cur = i == m_current;
        if (m_tabs[i].primary) {
            p.setPen(Qt::NoPen);
            p.setBrush(i == m_hover ? pal.accentDeep : pal.accent);
            p.drawRoundedRect(r.adjusted(2, 2, -2, -4), 7, 7);
            p.setPen(Qt::white);
        } else {
            if (i == m_hover && !cur) { p.setPen(Qt::NoPen); p.setBrush(pal.surfaceHover); p.drawRoundedRect(r.adjusted(0, 2, 0, -4), 7, 7); }
            p.setPen(cur ? pal.accentDeep : pal.text);
        }
        p.setFont(theme.uiFont(Design::Type::body, cur ? QFont::Bold : QFont::DemiBold));
        p.drawText(r, Qt::AlignCenter, m_tabs[i].title);
        if (cur && !m_tabs[i].primary) { p.setPen(Qt::NoPen); p.setBrush(pal.accent); p.drawRoundedRect(QRectF(r.left() + 10, height() - 3, r.width() - 20, 3), 1.5, 1.5); }
    }
    if (hasFocus()) { p.setBrush(Qt::NoBrush); p.setPen(QPen(pal.accent, 1, Qt::DotLine)); p.drawRect(rect().adjusted(1, 1, -1, -1)); }
}

void RibbonTabStrip::mousePressEvent(QMouseEvent *e) { const int i = indexAt(e->position()); if (i >= 0) setCurrentIndex(i); }
void RibbonTabStrip::mouseMoveEvent(QMouseEvent *e) { m_hover = indexAt(e->position()); update(); }
void RibbonTabStrip::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Qt::Key_Right) setCurrentIndex(qMin(m_current + 1, int(m_tabs.size()) - 1));
    else if (e->key() == Qt::Key_Left) setCurrentIndex(qMax(m_current - 1, 0));
    else QWidget::keyPressEvent(e);
}

// ---------------- Ribbon ----------------
Ribbon::Ribbon(QWidget *parent) : QWidget(parent)
{
    auto *col = new QVBoxLayout(this);
    col->setContentsMargins(8, 0, 8, 8);
    col->setSpacing(0);
    m_topRow = new QHBoxLayout;
    m_topRow->setContentsMargins(0, 0, 0, 0);
    m_topRow->setSpacing(6);
    m_strip = new RibbonTabStrip(this);
    m_topRow->addWidget(m_strip, 1);
    col->addLayout(m_topRow);
    m_pages = new FadeStack(this);
    m_pages->setFixedHeight(96);
    col->addWidget(m_pages);
    connect(m_strip, &RibbonTabStrip::currentChanged, this, [this](int i) { m_pages->fadeTo(m_pages->widget(i)); });
}

RibbonPage *Ribbon::addPage(const QString &title, bool primary)
{
    auto *scroll = new RibbonScroll(m_pages);
    auto *page = new RibbonPage;
    scroll->setWidget(page);
    m_pages->addWidget(scroll);
    m_strip->addTab(title, primary);
    return page;
}

void Ribbon::setCurrentIndex(int i) { m_strip->setCurrentIndex(i); }
void Ribbon::setCornerWidget(QWidget *w) { m_topRow->addWidget(w); }

void Ribbon::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), pal.chrome); // tab row and ribbon sit on the same tint as the title bar
    const QRectF card = QRectF(m_pages->geometry()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(QPen(pal.border, 1));
    p.setBrush(pal.surface);
    p.drawRoundedRect(card, 10, 10); // the ribbon itself is a rounded card
}
