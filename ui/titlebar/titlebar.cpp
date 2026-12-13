#include "titlebar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QWindow>

#include "core/designtokens.h"
#include "core/thememanager.h"
#include "ui/widgets/iconbutton.h"
#include "ui/widgets/themeutil.h"

TitleBar::TitleBar(QWidget *parent) : QWidget(parent)
{
    setFixedHeight(Design::Window::titleBarHeight);
    auto &theme = ThemeManager::instance();

    m_back = new IconButton(QStringLiteral("back"), tr("Back to launcher"), this);
    m_logo = new QLabel(this);
    m_brand = new QLabel(QStringLiteral("MyOpenSpace"), this);
    m_context = new QLabel(this);
    m_help = new IconButton(QStringLiteral("help"), tr("About MyOpenSpace (F1)"), this);
    m_settings = new IconButton(QStringLiteral("settings"), tr("Settings"), this);
    m_theme = new IconButton(QStringLiteral("moon"), tr("Toggle light/dark theme"), this);
    m_min = new IconButton(QStringLiteral("minimize"), tr("Minimize"), this);
    m_max = new IconButton(QStringLiteral("maximize"), tr("Maximize"), this);
    m_close = new IconButton(QStringLiteral("close"), tr("Close"), this);
    m_qSave = new IconButton(QStringLiteral("save"), tr("Save (Ctrl+S)"), this);
    m_qUndo = new IconButton(QStringLiteral("undo"), tr("Undo (Ctrl+Z)"), this);
    m_qRedo = new IconButton(QStringLiteral("redo"), tr("Redo (Ctrl+Y)"), this);
    m_doc = new QLabel(this);
    for (IconButton *b : { m_back, m_help, m_settings, m_theme, m_min, m_max, m_close, m_qSave, m_qUndo, m_qRedo }) b->setOnChrome(true);
    for (QLabel *l : { m_logo, m_brand, m_context, m_doc }) l->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_back->hide();
    m_context->hide();
    m_qSave->hide();
    m_qUndo->hide();
    m_qRedo->hide();
    m_doc->hide();
    m_doc->setFont(theme.uiFont(Design::Type::body));
    m_brand->setFont(theme.uiFont(Design::Type::body, QFont::DemiBold));
    m_context->setFont(theme.uiFont(Design::Type::body));

    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(Design::Space::md, 0, Design::Space::sm, 0);
    row->setSpacing(Design::Space::sm);
    row->addWidget(m_back);
    row->addWidget(m_logo);
    row->addWidget(m_brand);
    row->addWidget(m_context);
    row->addSpacing(Design::Space::md);
    row->addWidget(m_qSave);
    row->addWidget(m_qUndo);
    row->addWidget(m_qRedo);
    row->addStretch(1);
    row->addWidget(m_doc);
    row->addStretch(1);
    row->addWidget(m_help);
    row->addWidget(m_settings);
    row->addWidget(m_theme);
    row->addSpacing(Design::Space::sm);
    row->addWidget(m_min);
    row->addWidget(m_max);
    row->addWidget(m_close);

    connect(m_qSave, &IconButton::clicked, this, &TitleBar::saveRequested);
    connect(m_qUndo, &IconButton::clicked, this, &TitleBar::undoRequested);
    connect(m_qRedo, &IconButton::clicked, this, &TitleBar::redoRequested);
    connect(m_back, &IconButton::clicked, this, &TitleBar::backRequested);
    connect(m_theme, &IconButton::clicked, &theme, &ThemeManager::toggleLightDark);
    connect(m_help, &IconButton::clicked, this, &TitleBar::aboutRequested);
    connect(m_settings, &IconButton::clicked, this, &TitleBar::settingsRequested);
    connect(m_min, &IconButton::clicked, this, &TitleBar::minimizeRequested);
    connect(m_max, &IconButton::clicked, this, &TitleBar::maximizeToggleRequested);
    connect(m_close, &IconButton::clicked, this, &TitleBar::closeRequested);
    connect(&theme, &ThemeManager::themeChanged, this, &TitleBar::refreshTheme);
    refreshTheme();
}

void TitleBar::refreshTheme()
{
    const auto &theme = ThemeManager::instance();
    const Palette &pal = theme.palette();
    setTextColor(m_brand, pal.chromeText);
    setTextColor(m_doc, pal.chromeText);
    QColor sec = pal.chromeText;
    sec.setAlphaF(0.75);
    setTextColor(m_context, sec);
    m_theme->setIconName(theme.isDark() ? QStringLiteral("sun") : QStringLiteral("moon"));

    const qreal dpr = devicePixelRatioF();
    const int size = 22;
    QPixmap pm(QStringLiteral(":/logo.png"));
    pm = pm.scaled(QSize(size, size) * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pm.setDevicePixelRatio(dpr);
    m_logo->setPixmap(pm);
    update();
}

void TitleBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(ThemeManager::instance().palette().chrome); // flat, like Office
    p.setClipRect(rect());
    p.drawRoundedRect(QRectF(0, 0, width(), height() + m_radius), m_radius, m_radius);
}

void TitleBar::setContext(const QString &appName)
{
    m_back->setVisible(!appName.isEmpty());
    m_context->setVisible(!appName.isEmpty());
    m_context->setText(QStringLiteral("›  ") + appName);
    for (QWidget *w : { static_cast<QWidget *>(m_qSave), static_cast<QWidget *>(m_qUndo), static_cast<QWidget *>(m_qRedo), static_cast<QWidget *>(m_doc) }) w->setVisible(!appName.isEmpty());
    if (appName.isEmpty()) m_doc->clear();
}

void TitleBar::setDocumentInfo(const QString &name, bool modified)
{
    m_doc->setText(name.isEmpty() ? QString() : name + (modified ? tr("  •  Edited") : tr("  •  Saved")));
}

void TitleBar::setMaximizedState(bool maximized)
{
    m_max->setIconName(maximized ? QStringLiteral("restore") : QStringLiteral("maximize"));
}

void TitleBar::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton && window()->windowHandle()) window()->windowHandle()->startSystemMove();
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) emit maximizeToggleRequested();
}
