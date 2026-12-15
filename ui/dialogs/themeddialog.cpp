#include "themeddialog.h"

#include <QDesktopServices>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "core/designtokens.h"
#include "core/iconprovider.h"
#include "core/thememanager.h"
#include "ui/widgets/themeutil.h"

ThemedDialog::ThemedDialog(QWidget *parent, const QString &title, const QString &subtitle, const QString &icon) : QDialog(parent)
{
    const auto &theme = ThemeManager::instance();
    const Palette &p = theme.palette();
    setWindowTitle(title);
    setMinimumWidth(460);
    setModal(true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 22, 26, 20);
    root->setSpacing(16);

    auto *head = new QHBoxLayout;
    head->setSpacing(14);
    if (!icon.isEmpty()) {
        const qreal dpr = devicePixelRatioF();
        const int box = 46;
        QPixmap pm(QSize(box, box) * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter pa(&pm);
        pa.setRenderHint(QPainter::Antialiasing);
        pa.setPen(Qt::NoPen);
        pa.setBrush(Design::mix(p.surface, p.accent, 0.16));
        pa.drawEllipse(QRectF(0, 0, box, box));
        pa.drawPixmap(QPointF((box - 24) / 2.0, (box - 24) / 2.0), Icons::pixmap(icon, p.accent, 24, dpr));
        pa.end();
        auto *badge = new QLabel(this);
        badge->setPixmap(pm);
        badge->setFixedSize(box, box);
        head->addWidget(badge, 0, Qt::AlignTop);
    }
    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    auto *t = new QLabel(title, this);
    t->setFont(theme.uiFont(16, QFont::DemiBold));
    t->setWordWrap(true);
    setTextColor(t, p.text);
    titles->addWidget(t);
    if (!subtitle.isEmpty()) {
        auto *s = new QLabel(subtitle, this);
        s->setWordWrap(true);
        setTextColor(s, p.textSecondary);
        titles->addWidget(s);
    }
    head->addLayout(titles, 1);
    root->addLayout(head);

    m_content = new QVBoxLayout;
    m_content->setSpacing(10);
    root->addLayout(m_content, 1);

    m_buttons = new QHBoxLayout;
    m_buttons->setSpacing(8);
    m_buttons->addStretch(1);
    root->addSpacing(4);
    root->addLayout(m_buttons);

    setStyleSheet(QStringLiteral("QPushButton{min-height:32px;padding:0 18px;border-radius:8px;border:1px solid %1;background:%2;color:%3;}"
                                 "QPushButton:hover{background:%4;}"
                                 "QPushButton#tdPrimary{background:%5;border:1px solid %5;color:white;font-weight:600;}"
                                 "QPushButton#tdPrimary:hover{background:%6;border:1px solid %6;}")
                      .arg(p.border.name(), p.surface.name(), p.text.name(), p.surfaceHover.name(), p.accent.name(), p.accentDeep.name()));
}

QFormLayout *ThemedDialog::form()
{
    if (!m_form) {
        m_form = new QFormLayout;
        m_form->setLabelAlignment(Qt::AlignLeft);
        m_form->setHorizontalSpacing(16);
        m_form->setVerticalSpacing(10);
        m_form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        m_content->addLayout(m_form);
    }
    return m_form;
}

QPushButton *ThemedDialog::addButton(const QString &text, const std::function<void()> &onClick, bool primary)
{
    auto *b = new QPushButton(text, this);
    if (primary) {
        b->setObjectName(QStringLiteral("tdPrimary"));
        b->setDefault(true);
    }
    connect(b, &QPushButton::clicked, this, [onClick] { if (onClick) onClick(); });
    m_buttons->addWidget(b);
    return b;
}

void ThemedDialog::addOkCancel(const QString &okText)
{
    addButton(tr("Cancel"), [this] { reject(); });
    addButton(okText, [this] { accept(); }, true);
}

void ThemedDialog::addCloseButton(const QString &text)
{
    addButton(text, [this] { accept(); }, true);
}

namespace FeatureDialog {

void underDevelopment(QWidget *parent, const QString &feature, const QString &details)
{
    QString name = feature;
    name.replace(QLatin1Char('\n'), QLatin1Char(' '));
    ThemedDialog dlg(parent, name, QObject::tr("Under development"), QStringLiteral("hourglass"));
    auto *body = new QLabel(QObject::tr("This feature isn't available in MyOpenSpace yet. It is planned and will arrive in a future update."), &dlg);
    body->setWordWrap(true);
    dlg.content()->addWidget(body);
    if (!details.isEmpty()) {
        auto *info = new QLabel(QObject::tr("What it will do: %1").arg(details), &dlg);
        info->setWordWrap(true);
        setTextColor(info, ThemeManager::instance().palette().textSecondary);
        dlg.content()->addWidget(info);
    }
    dlg.addButton(QObject::tr("Request this feature"), [name] {
        const QString title = QString::fromUtf8(QUrl::toPercentEncoding(QStringLiteral("Feature request: ") + name));
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/arshc0der/MyOpenSpace/issues/new?title=") + title));
    });
    dlg.addCloseButton(QObject::tr("Got it"));
    dlg.exec();
}

} // namespace FeatureDialog
