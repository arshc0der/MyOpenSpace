#pragma once
#include <QColor>
#include <QImage>

// Pixel operations used by the picture tools in MyWord. Every function returns a new image and never touches its input.
namespace PictureOps {
QImage crop(const QImage &src, double leftPct, double topPct, double rightPct, double bottomPct);
QImage cropToAspect(const QImage &src, double aspect);   // centred; aspect = width / height
QImage rotate(const QImage &src, int degrees);
QImage flip(const QImage &src, bool horizontal);
QImage brightnessContrast(const QImage &src, int brightness, int contrast); // both -100..100
QImage saturation(const QImage &src, int percent);                         // 0 grey .. 200 vivid
QImage grayscale(const QImage &src);
QImage sepia(const QImage &src);
QImage invert(const QImage &src);
QImage blackAndWhite(const QImage &src, int threshold);                    // 0..255
QImage tint(const QImage &src, const QColor &color, int strengthPct);      // recolour towards `color`
QImage blur(const QImage &src, int radius);
QImage sharpen(const QImage &src, int amountPct);
QImage pixelate(const QImage &src, int block);
QImage emboss(const QImage &src);
QImage sketch(const QImage &src);
QImage opacity(const QImage &src, int percent);                            // 0 invisible .. 100 solid
QImage roundCorners(const QImage &src, int radiusPct);                     // 50 gives an oval / circle
QImage border(const QImage &src, const QColor &color, int width);
QImage shadow(const QImage &src, int offset, int blurRadius);
QImage removeBackground(const QImage &src, int tolerancePct);              // makes the colour found at the corners transparent
QImage scaleToWidth(const QImage &src, int maxWidth);                      // only ever makes the picture smaller
QImage reencode(const QImage &src, int jpegQuality);                       // flattens onto white and compresses
}
