#include "pictureops.h"

#include <QBuffer>
#include <QPainter>
#include <QPainterPath>
#include <QVector>
#include <algorithm>
#include <cmath>
#include <vector>

namespace PictureOps {
namespace {

inline int clamp8(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

template <typename F>
QImage mapPixels(const QImage &src, F f)
{
    QImage out = src.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < out.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) line[x] = f(line[x]);
    }
    return out;
}

QVector<int> grayPlane(const QImage &img)
{
    const QImage g = img.convertToFormat(QImage::Format_ARGB32);
    QVector<int> out(g.width() * g.height());
    for (int y = 0; y < g.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(g.constScanLine(y));
        for (int x = 0; x < g.width(); ++x) out[y * g.width() + x] = qGray(line[x]);
    }
    return out;
}

} // namespace

QImage crop(const QImage &src, double l, double t, double r, double b)
{
    if (src.isNull()) return src;
    const int w = src.width(), h = src.height();
    const int x = int(w * l / 100.0), y = int(h * t / 100.0);
    const int cw = w - x - int(w * r / 100.0), ch = h - y - int(h * b / 100.0);
    if (cw < 8 || ch < 8) return src;
    return src.copy(x, y, cw, ch);
}

QImage cropToAspect(const QImage &src, double aspect)
{
    if (src.isNull() || aspect <= 0) return src;
    const double current = double(src.width()) / src.height();
    int w = src.width(), h = src.height();
    if (current > aspect) w = qRound(h * aspect);
    else h = qRound(w / aspect);
    return src.copy((src.width() - w) / 2, (src.height() - h) / 2, w, h);
}

QImage rotate(const QImage &src, int degrees)
{
    QTransform t;
    t.rotate(degrees);
    return src.transformed(t, Qt::SmoothTransformation);
}

QImage flip(const QImage &src, bool horizontal)
{
    return src.mirrored(horizontal, !horizontal);
}

QImage brightnessContrast(const QImage &src, int brightness, int contrast)
{
    const double c = contrast * 2.55;
    const double factor = (259.0 * (c + 255.0)) / (255.0 * (259.0 - c));
    const int add = qRound(brightness * 2.55);
    return mapPixels(src, [=](QRgb p) {
        return qRgba(clamp8(qRound(factor * (qRed(p) - 128) + 128) + add), clamp8(qRound(factor * (qGreen(p) - 128) + 128) + add),
                     clamp8(qRound(factor * (qBlue(p) - 128) + 128) + add), qAlpha(p));
    });
}

QImage saturation(const QImage &src, int percent)
{
    const double s = percent / 100.0;
    return mapPixels(src, [=](QRgb p) {
        const int g = qGray(p);
        return qRgba(clamp8(qRound(g + (qRed(p) - g) * s)), clamp8(qRound(g + (qGreen(p) - g) * s)), clamp8(qRound(g + (qBlue(p) - g) * s)), qAlpha(p));
    });
}

QImage grayscale(const QImage &src)
{
    return mapPixels(src, [](QRgb p) { const int g = qGray(p); return qRgba(g, g, g, qAlpha(p)); });
}

QImage sepia(const QImage &src)
{
    return mapPixels(src, [](QRgb p) {
        const int r = qRed(p), g = qGreen(p), b = qBlue(p);
        return qRgba(clamp8(qRound(0.393 * r + 0.769 * g + 0.189 * b)), clamp8(qRound(0.349 * r + 0.686 * g + 0.168 * b)),
                     clamp8(qRound(0.272 * r + 0.534 * g + 0.131 * b)), qAlpha(p));
    });
}

QImage invert(const QImage &src)
{
    return mapPixels(src, [](QRgb p) { return qRgba(255 - qRed(p), 255 - qGreen(p), 255 - qBlue(p), qAlpha(p)); });
}

QImage blackAndWhite(const QImage &src, int threshold)
{
    return mapPixels(src, [=](QRgb p) { const int v = qGray(p) >= threshold ? 255 : 0; return qRgba(v, v, v, qAlpha(p)); });
}

QImage tint(const QImage &src, const QColor &color, int strengthPct)
{
    const double s = strengthPct / 100.0;
    return mapPixels(src, [=](QRgb p) {
        const double g = qGray(p) / 255.0;
        const double r = color.red() * g, gr = color.green() * g, b = color.blue() * g;
        return qRgba(clamp8(qRound(qRed(p) * (1 - s) + r * s)), clamp8(qRound(qGreen(p) * (1 - s) + gr * s)), clamp8(qRound(qBlue(p) * (1 - s) + b * s)), qAlpha(p));
    });
}

QImage blur(const QImage &src, int radius)
{
    if (radius <= 0 || src.isNull()) return src;
    QImage a = src.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const int w = a.width(), h = a.height();
    QImage b(w, h, a.format());
    // horizontal pass: a -> b
    for (int y = 0; y < h; ++y) {
        const QRgb *in = reinterpret_cast<const QRgb *>(a.constScanLine(y));
        QRgb *out = reinterpret_cast<QRgb *>(b.scanLine(y));
        for (int x = 0; x < w; ++x) {
            int sa = 0, sr = 0, sg = 0, sb = 0, n = 0;
            for (int k = qMax(0, x - radius); k <= qMin(w - 1, x + radius); ++k) {
                sa += qAlpha(in[k]); sr += qRed(in[k]); sg += qGreen(in[k]); sb += qBlue(in[k]); ++n;
            }
            out[x] = qRgba(sr / n, sg / n, sb / n, sa / n);
        }
    }
    // vertical pass: b -> a
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            int sa = 0, sr = 0, sg = 0, sb = 0, n = 0;
            for (int k = qMax(0, y - radius); k <= qMin(h - 1, y + radius); ++k) {
                const QRgb p = reinterpret_cast<const QRgb *>(b.constScanLine(k))[x];
                sa += qAlpha(p); sr += qRed(p); sg += qGreen(p); sb += qBlue(p); ++n;
            }
            reinterpret_cast<QRgb *>(a.scanLine(y))[x] = qRgba(sr / n, sg / n, sb / n, sa / n);
        }
    }
    return a.convertToFormat(QImage::Format_ARGB32);
}

QImage sharpen(const QImage &src, int amountPct)
{
    if (src.isNull() || amountPct <= 0) return src;
    const QImage soft = blur(src, 2).convertToFormat(QImage::Format_ARGB32);
    QImage out = src.convertToFormat(QImage::Format_ARGB32);
    const double k = amountPct / 100.0;
    for (int y = 0; y < out.height(); ++y) {
        QRgb *o = reinterpret_cast<QRgb *>(out.scanLine(y));
        const QRgb *s = reinterpret_cast<const QRgb *>(soft.constScanLine(y));
        for (int x = 0; x < out.width(); ++x)
            o[x] = qRgba(clamp8(qRound(qRed(o[x]) + k * (qRed(o[x]) - qRed(s[x])))), clamp8(qRound(qGreen(o[x]) + k * (qGreen(o[x]) - qGreen(s[x])))),
                         clamp8(qRound(qBlue(o[x]) + k * (qBlue(o[x]) - qBlue(s[x])))), qAlpha(o[x]));
    }
    return out;
}

QImage pixelate(const QImage &src, int block)
{
    if (src.isNull() || block < 2) return src;
    const int w = qMax(1, src.width() / block), h = qMax(1, src.height() / block);
    return src.scaled(w, h, Qt::IgnoreAspectRatio, Qt::FastTransformation).scaled(src.size(), Qt::IgnoreAspectRatio, Qt::FastTransformation);
}

QImage emboss(const QImage &src)
{
    if (src.isNull()) return src;
    const int w = src.width(), h = src.height();
    const QVector<int> g = grayPlane(src);
    QImage out(w, h, QImage::Format_ARGB32);
    auto at = [&](int x, int y) { return g[qBound(0, y, h - 1) * w + qBound(0, x, w - 1)]; };
    for (int y = 0; y < h; ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const int v = -2 * at(x - 1, y - 1) - at(x, y - 1) - at(x - 1, y) + at(x + 1, y) + at(x, y + 1) + 2 * at(x + 1, y + 1);
            const int c = clamp8(128 + v);
            line[x] = qRgba(c, c, c, 255);
        }
    }
    return out;
}

QImage sketch(const QImage &src)
{
    if (src.isNull()) return src;
    const int w = src.width(), h = src.height();
    const QVector<int> g = grayPlane(src);
    QImage out(w, h, QImage::Format_ARGB32);
    auto at = [&](int x, int y) { return g[qBound(0, y, h - 1) * w + qBound(0, x, w - 1)]; };
    for (int y = 0; y < h; ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const int gx = -at(x - 1, y - 1) - 2 * at(x - 1, y) - at(x - 1, y + 1) + at(x + 1, y - 1) + 2 * at(x + 1, y) + at(x + 1, y + 1);
            const int gy = -at(x - 1, y - 1) - 2 * at(x, y - 1) - at(x + 1, y - 1) + at(x - 1, y + 1) + 2 * at(x, y + 1) + at(x + 1, y + 1);
            const int c = clamp8(255 - int(std::sqrt(double(gx * gx + gy * gy))));
            line[x] = qRgba(c, c, c, 255);
        }
    }
    return out;
}

QImage opacity(const QImage &src, int percent)
{
    const double k = qBound(0, percent, 100) / 100.0;
    return mapPixels(src, [=](QRgb p) { return qRgba(qRed(p), qGreen(p), qBlue(p), qRound(qAlpha(p) * k)); });
}

QImage roundCorners(const QImage &src, int radiusPct)
{
    if (src.isNull()) return src;
    QImage out(src.size(), QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const double r = qMin(src.width(), src.height()) * qBound(0, radiusPct, 50) / 100.0;
    QPainterPath path;
    path.addRoundedRect(QRectF(QPointF(0, 0), QSizeF(src.size())), r, r);
    p.setClipPath(path);
    p.drawImage(0, 0, src);
    p.end();
    return out.convertToFormat(QImage::Format_ARGB32);
}

QImage border(const QImage &src, const QColor &color, int width)
{
    if (src.isNull() || width <= 0) return src;
    QImage out = src.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QPainter p(&out);
    p.setPen(QPen(color, width * 2.0, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    p.setBrush(Qt::NoBrush);
    p.drawRect(QRectF(0, 0, out.width() - 1, out.height() - 1));
    p.end();
    return out.convertToFormat(QImage::Format_ARGB32);
}

QImage shadow(const QImage &src, int offset, int blurRadius)
{
    if (src.isNull()) return src;
    const int pad = blurRadius + 2;
    QImage canvas(src.width() + 2 * pad + offset, src.height() + 2 * pad + offset, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    QImage sil = mapPixels(src, [](QRgb p) { return qRgba(0, 0, 0, qAlpha(p)); });
    sil = blur(sil, blurRadius);
    QPainter p(&canvas);
    p.setOpacity(0.55);
    p.drawImage(pad + offset, pad + offset, sil);
    p.setOpacity(1.0);
    p.drawImage(pad, pad, src);
    p.end();
    return canvas.convertToFormat(QImage::Format_ARGB32);
}

QImage removeBackground(const QImage &src, int tolerancePct)
{
    if (src.isNull()) return src;
    QImage img = src.convertToFormat(QImage::Format_ARGB32);
    const int w = img.width(), h = img.height();
    const double limit = 441.7 * qBound(0, tolerancePct, 100) / 100.0; // 441.7 = the largest RGB distance
    std::vector<char> seen(size_t(w) * h, 0);
    std::vector<int> stack;
    auto pixel = [&](int x, int y) { return reinterpret_cast<QRgb *>(img.scanLine(y))[x]; };
    auto close = [&](QRgb a, QRgb b) {
        const double dr = qRed(a) - qRed(b), dg = qGreen(a) - qGreen(b), db = qBlue(a) - qBlue(b);
        return std::sqrt(dr * dr + dg * dg + db * db) <= limit;
    };
    const QPoint corners[4] = { { 0, 0 }, { w - 1, 0 }, { 0, h - 1 }, { w - 1, h - 1 } };
    for (const QPoint &c : corners) {
        const QRgb ref = pixel(c.x(), c.y());
        stack.push_back(c.y() * w + c.x());
        while (!stack.empty()) {
            const int idx = stack.back();
            stack.pop_back();
            if (seen[idx]) continue;
            const int x = idx % w, y = idx / w;
            if (!close(pixel(x, y), ref)) continue;
            seen[idx] = 1;
            if (x > 0) stack.push_back(idx - 1);
            if (x < w - 1) stack.push_back(idx + 1);
            if (y > 0) stack.push_back(idx - w);
            if (y < h - 1) stack.push_back(idx + w);
        }
    }
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            if (seen[size_t(y) * w + x]) reinterpret_cast<QRgb *>(img.scanLine(y))[x] = qRgba(0, 0, 0, 0);
    return img;
}

QImage scaleToWidth(const QImage &src, int maxWidth)
{
    if (src.isNull() || src.width() <= maxWidth || maxWidth < 16) return src;
    return src.scaledToWidth(maxWidth, Qt::SmoothTransformation);
}

QImage reencode(const QImage &src, int jpegQuality)
{
    if (src.isNull()) return src;
    QImage flat(src.size(), QImage::Format_RGB32);
    flat.fill(Qt::white);
    QPainter p(&flat);
    p.drawImage(0, 0, src);
    p.end();
    QByteArray bytes;
    QBuffer buf(&bytes);
    buf.open(QIODevice::WriteOnly);
    flat.save(&buf, "JPG", qBound(10, jpegQuality, 100));
    QImage out;
    if (!out.loadFromData(bytes, "JPG")) return src;
    return out;
}

} // namespace PictureOps
