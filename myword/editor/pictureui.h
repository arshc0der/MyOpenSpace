#pragma once
#include <QImage>
#include <QList>
#include <QString>
#include <functional>

class QColor;
class QWidget;

// Shared pieces of the picture tools: a dialog with sliders and a live preview.
namespace PictureUi {

struct SliderSpec {
    QString label;
    int min, max, value;
    QString suffix;
};

// op(image, slider values, scale): `scale` is 1.0 for the real picture and < 1.0 for the small preview, so that
// operations measured in pixels (blur radius, border width ...) look the same in the preview.
using Op = std::function<QImage(const QImage &, const QList<int> &, double)>;

// Shows the sliders and a live preview. Returns true when the user accepted; `result` then holds the edited full-size picture.
// If `color` is given, a colour button is shown as well (the op reads it through the pointer).
bool adjust(QWidget *parent, const QString &title, const QString &subtitle, const QString &icon, const QImage &src, const QList<SliderSpec> &sliders,
            const Op &op, QImage *result, QColor *color = nullptr);

} // namespace PictureUi
