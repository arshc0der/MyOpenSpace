#include "pictureui.h"

#include <QColorDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

#include "core/thememanager.h"
#include "ui/dialogs/themeddialog.h"

namespace PictureUi {

namespace {
// Light checkerboard so transparent areas of a picture are visible in the preview.
QPixmap checker(const QSize &size, qreal dpr)
{
    QPixmap pm(size * dpr);
    pm.setDevicePixelRatio(dpr);
    QPainter p(&pm);
    for (int y = 0; y < size.height(); y += 10)
        for (int x = 0; x < size.width(); x += 10) p.fillRect(x, y, 10, 10, ((x / 10 + y / 10) % 2) ? QColor("#E6E8EE") : QColor("#F7F8FA"));
    return pm;
}
} // namespace

bool adjust(QWidget *parent, const QString &title, const QString &subtitle, const QString &icon, const QImage &src, const QList<SliderSpec> &sliders,
            const Op &op, QImage *result, QColor *color)
{
    ThemedDialog dlg(parent, title, subtitle, icon);
    const QSize box(380, 250);
    const QImage small = src.scaled(box, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    const double scale = src.width() > 0 ? double(small.width()) / src.width() : 1.0;

    auto *preview = new QLabel(&dlg);
    preview->setFixedSize(box);
    preview->setAlignment(Qt::AlignCenter);
    dlg.content()->addWidget(preview, 0, Qt::AlignHCenter);

    QList<int> values;
    for (const SliderSpec &s : sliders) values << s.value;
    auto render = [&, preview] {
        const QImage out = op(small, values, scale);
        QPixmap pm = checker(box, dlg.devicePixelRatioF());
        QPainter p(&pm);
        const QPixmap shown = QPixmap::fromImage(out.scaled(box, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        p.drawPixmap(QPointF((box.width() - shown.width() / shown.devicePixelRatio()) / 2.0, (box.height() - shown.height() / shown.devicePixelRatio()) / 2.0), shown);
        p.end();
        preview->setPixmap(pm);
    };

    QList<QSlider *> bars;
    for (int i = 0; i < sliders.size(); ++i) {
        const SliderSpec &s = sliders[i];
        auto *row = new QWidget(&dlg);
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 0, 0, 0);
        auto *slider = new QSlider(Qt::Horizontal, row);
        slider->setRange(s.min, s.max);
        slider->setValue(s.value);
        auto *value = new QLabel(QString::number(s.value) + s.suffix, row);
        value->setMinimumWidth(56);
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        h->addWidget(slider, 1);
        h->addWidget(value);
        dlg.form()->addRow(s.label, row);
        QObject::connect(slider, &QSlider::valueChanged, slider, [&, i, value, suffix = s.suffix](int v) {
            values[i] = v;
            value->setText(QString::number(v) + suffix);
            render();
        });
        bars << slider;
    }
    if (color) {
        auto *button = new QPushButton(&dlg);
        button->setFixedWidth(100);
        auto paint = [button, color] {
            button->setText(color->name().toUpper());
            button->setStyleSheet(QStringLiteral("QPushButton{background:%1;color:%2;}").arg(color->name(), color->lightness() > 140 ? QStringLiteral("#000000") : QStringLiteral("#ffffff")));
        };
        paint();
        QObject::connect(button, &QPushButton::clicked, button, [&, button, color, paint] {
            const QColor c = QColorDialog::getColor(*color, &dlg, QObject::tr("Choose a colour"));
            if (c.isValid()) {
                *color = c;
                paint();
                render();
            }
        });
        dlg.form()->addRow(QObject::tr("Colour"), button);
    }
    render();
    dlg.addOkCancel(QObject::tr("Apply"));
    if (dlg.exec() != QDialog::Accepted) return false;
    if (result) *result = op(src, values, 1.0);
    return true;
}

} // namespace PictureUi
