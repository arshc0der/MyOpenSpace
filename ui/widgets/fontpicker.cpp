#include "fontpicker.h"

#include <QFontDatabase>
#include <QFontMetrics>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QScreen>
#include <QVBoxLayout>

#include "core/iconprovider.h"
#include "core/thememanager.h"

namespace {
constexpr int kShadow = 12;       // room around the card for the drop shadow
constexpr int kPopupWidth = 320;  // card width
constexpr int kPopupHeight = 410; // card height
}

class FontPicker::Popup : public QWidget
{
public:
    Popup(FontPicker *owner, const QStringList &families, const QString &current)
        : QWidget(owner, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint), m_owner(owner)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_DeleteOnClose);
        const Palette &p = ThemeManager::instance().palette();

        auto *outer = new QVBoxLayout(this);
        outer->setContentsMargins(kShadow, kShadow - 4, kShadow, kShadow + 4);
        auto *card = new QFrame(this);
        card->setObjectName(QStringLiteral("fpCard"));
        auto *shadow = new QGraphicsDropShadowEffect(card);
        shadow->setBlurRadius(26);
        shadow->setOffset(0, 5);
        shadow->setColor(QColor(0, 0, 0, ThemeManager::instance().isDark() ? 140 : 70));
        card->setGraphicsEffect(shadow);
        outer->addWidget(card);

        auto *col = new QVBoxLayout(card);
        col->setContentsMargins(8, 8, 8, 6);
        col->setSpacing(6);

        m_search = new QLineEdit(card);
        m_search->setPlaceholderText(tr("Search fonts…"));
        m_search->setClearButtonEnabled(true);
        m_search->setFixedHeight(32);
        m_search->setAccessibleName(tr("Search fonts"));
        m_search->addAction(QIcon(Icons::pixmap(QStringLiteral("find"), p.textSecondary, 16, devicePixelRatioF())), QLineEdit::LeadingPosition);
        m_search->installEventFilter(this);
        col->addWidget(m_search);

        m_list = new QListWidget(card);
        m_list->setFrameShape(QFrame::NoFrame);
        m_list->setUniformItemSizes(true);
        m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_list->setTextElideMode(Qt::ElideRight);
        m_list->setMouseTracking(true);
        m_list->setFocusPolicy(Qt::NoFocus); // typing always goes to the search box
        col->addWidget(m_list, 1);

        m_info = new QLabel(card);
        m_info->setObjectName(QStringLiteral("fpInfo"));
        col->addWidget(m_info);

        QListWidgetItem *currentItem = nullptr;
        for (const QString &family : families) {
            auto *it = new QListWidgetItem(family, m_list);
            QFont f(family);
            f.setPointSizeF(13);
            if (QFontMetrics(f).inFontUcs4(U'A')) it->setFont(f); // symbol / non-Latin fonts keep the UI font so the name stays readable
            if (family.compare(current, Qt::CaseInsensitive) == 0) currentItem = it;
        }
        if (currentItem) m_list->setCurrentItem(currentItem);
        updateInfo();

        connect(m_search, &QLineEdit::textChanged, this, [this](const QString &t) { applyFilter(t); });
        connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem *it) { choose(it); });

        card->setStyleSheet(QStringLiteral(
            "#fpCard{background:%1;border:1px solid %2;border-radius:12px;}"
            "QLineEdit{background:%3;border:1px solid %2;border-radius:8px;padding:0 8px;color:%4;selection-background-color:%5;selection-color:white;}"
            "QLineEdit:focus{border:1px solid %5;}"
            "QListWidget{background:transparent;outline:0;color:%4;}"
            "QListWidget::item{padding:6px 10px;border-radius:6px;margin:1px 2px;}"
            "QListWidget::item:hover{background:%6;}"
            "QListWidget::item:selected{background:%5;color:white;}"
            "#fpInfo{color:%7;font-size:11px;padding:2px 6px 0 6px;}"
            "QScrollBar:vertical{background:transparent;width:10px;margin:2px 1px 2px 0;}"
            "QScrollBar::handle:vertical{background:rgba(%8);border-radius:4px;min-height:36px;margin:0 1px;}"
            "QScrollBar::handle:vertical:hover,QScrollBar::handle:vertical:pressed{background:%5;}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}")
                                .arg(p.surface.name(), p.border.name(), p.window.name(), p.text.name(), p.accent.name(), p.surfaceHover.name(), p.textSecondary.name(),
                                     QStringLiteral("%1,%2,%3,120").arg(p.textSecondary.red()).arg(p.textSecondary.green()).arg(p.textSecondary.blue())));
        setFixedSize(kPopupWidth + 2 * kShadow, kPopupHeight + 2 * kShadow);
    }

    void focusSearch()
    {
        m_search->setFocus();
        if (QListWidgetItem *it = m_list->currentItem()) m_list->scrollToItem(it, QAbstractItemView::PositionAtCenter);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_search && event->type() == QEvent::KeyPress) {
            const int key = static_cast<QKeyEvent *>(event)->key();
            switch (key) {
            case Qt::Key_Down: step(1); return true;
            case Qt::Key_Up: step(-1); return true;
            case Qt::Key_PageDown: step(8); return true;
            case Qt::Key_PageUp: step(-8); return true;
            case Qt::Key_Return:
            case Qt::Key_Enter:
                if (QListWidgetItem *it = m_list->currentItem()) if (!it->isHidden()) choose(it);
                return true;
            case Qt::Key_Escape: close(); return true;
            default: break;
            }
        }
        return QWidget::eventFilter(watched, event);
    }

private:
    void choose(QListWidgetItem *it)
    {
        const QString family = it->text();
        FontPicker *owner = m_owner;
        close();
        owner->pick(family);
    }

    void step(int amount)
    {
        const int dir = amount > 0 ? 1 : -1;
        int row = m_list->currentRow();
        for (int n = 0; n < qAbs(amount); ++n) {
            int next = row + dir;
            while (next >= 0 && next < m_list->count() && m_list->item(next)->isHidden()) next += dir;
            if (next < 0 || next >= m_list->count()) break;
            row = next;
        }
        if (row >= 0) m_list->setCurrentRow(row);
    }

    void updateInfo()
    {
        int shown = 0;
        for (int i = 0; i < m_list->count(); ++i) if (!m_list->item(i)->isHidden()) ++shown;
        m_info->setText(shown ? tr("%1 fonts").arg(shown) : tr("No matching fonts"));
    }

    void applyFilter(const QString &text)
    {
        const QString needle = text.trimmed();
        QListWidgetItem *best = nullptr;
        for (int i = 0; i < m_list->count(); ++i) {
            QListWidgetItem *it = m_list->item(i);
            const bool ok = needle.isEmpty() || it->text().contains(needle, Qt::CaseInsensitive);
            it->setHidden(!ok);
            if (ok && needle.isEmpty() == false && !best && it->text().startsWith(needle, Qt::CaseInsensitive)) best = it;
        }
        if (!best) {
            for (int i = 0; i < m_list->count(); ++i) if (!m_list->item(i)->isHidden()) { best = m_list->item(i); break; }
        }
        if (needle.isEmpty()) {
            if (QListWidgetItem *cur = m_list->currentItem()) m_list->scrollToItem(cur, QAbstractItemView::PositionAtCenter);
        } else if (best) {
            m_list->setCurrentItem(best);
            m_list->scrollToTop();
        }
        updateInfo();
    }

    FontPicker *m_owner;
    QLineEdit *m_search = nullptr;
    QListWidget *m_list = nullptr;
    QLabel *m_info = nullptr;
};

FontPicker::FontPicker(QWidget *parent) : QComboBox(parent)
{
    setEditable(false);
    setAccessibleName(tr("Font"));
    QStringList families = QFontDatabase::families();
    families.removeIf([](const QString &f) { return f.startsWith(QLatin1Char('@')); });
    addItems(families);
}

void FontPicker::setCurrentFont(const QFont &font)
{
    const QString family = font.family();
    int i = findText(family, Qt::MatchFixedString);
    if (i < 0) {
        addItem(family);
        i = count() - 1;
    }
    setCurrentIndex(i);
}

void FontPicker::showPopup()
{
    if (m_popup) return;
    if (m_closedAt.isValid() && m_closedAt.elapsed() < 250) return; // the click that closed the popup must not reopen it
    QStringList families;
    families.reserve(count());
    for (int i = 0; i < count(); ++i) families << itemText(i);
    m_popup = new Popup(this, families, currentText());
    connect(m_popup, &QObject::destroyed, this, [this] {
        m_popup = nullptr;
        m_closedAt.start();
    });

    QPoint pos = mapToGlobal(QPoint(-kShadow, height() - kShadow + 6));
    const QRect area = (screen() ? screen() : QGuiApplication::primaryScreen())->availableGeometry();
    if (pos.y() + m_popup->height() > area.bottom()) pos.setY(mapToGlobal(QPoint(0, 0)).y() - m_popup->height() + kShadow - 6);
    pos.setX(qBound(area.left(), pos.x(), area.right() - m_popup->width()));
    pos.setY(qMax(area.top(), pos.y()));
    m_popup->move(pos);
    m_popup->show();
    m_popup->focusSearch();
}

void FontPicker::hidePopup()
{
    if (m_popup) m_popup->close();
}

void FontPicker::pick(const QString &family)
{
    const int i = findText(family, Qt::MatchFixedString);
    if (i >= 0) setCurrentIndex(i);
    emit fontPicked(family);
}
