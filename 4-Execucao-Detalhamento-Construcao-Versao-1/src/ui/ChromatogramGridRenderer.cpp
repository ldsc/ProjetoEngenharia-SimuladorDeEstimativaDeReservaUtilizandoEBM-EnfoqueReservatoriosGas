#include "ChromatogramGridRenderer.h"

#include <QCoreApplication>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

double ChromatogramGridRenderer::suggestedHeight(int count, int columns, bool photos)
{
    const int rows = (std::max(count, 1) + columns - 1) / std::max(columns, 1);
    const double cellWidth = 900.0 / std::max(columns, 1);
    return 40 + rows * (photos ? cellWidth + 22 : std::max(110.0, cellWidth * 0.42));
}

void ChromatogramGridRenderer::paintChromatograms(QPainter &painter, const QRectF &rect,
    const QVector<GridEntry> &entries, const GridOptions &options)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect, Qt::white);
    const double unit = std::max(0.6, rect.width() / 900.0);
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(13 * unit));
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRectF(rect.left() + 8 * unit, rect.top(), rect.width(), 26 * unit), Qt::AlignVCenter, options.title);
    const int columns = std::max(1, options.columns);
    const int rows = (entries.size() + columns - 1) / columns;
    const QRectF area = rect.adjusted(0, 28 * unit, 0, 0);
    const double w = area.width() / columns, h = rows > 0 ? area.height() / rows : 0;
    font.setPixelSize(static_cast<int>(10 * unit));
    for (int i = 0; i < entries.size(); ++i) {
        const GridEntry &e = entries.at(i);
        const QRectF cell(area.left() + (i % columns) * w, area.top() + (i / columns) * h, w, h);
        const QRectF plot = cell.adjusted(8 * unit, 16 * unit, -8 * unit, -18 * unit);
        font.setBold(true);
        painter.setFont(font);
        painter.setPen(e.color);
        painter.drawText(QRectF(plot.left(), cell.top() + 2 * unit, plot.width(), 14 * unit), Qt::AlignLeft | Qt::AlignVCenter, e.name);
        font.setBold(false);
        painter.setFont(font);
        const QVector<double> &t = e.chromatogram.time;
        const QVector<double> y = e.chromatogram.channels.value(options.channel);
        QVector<int> idx;
        double lo = 1e300, hi = -1e300;
        for (int k = 0; k < t.size() && k < y.size(); ++k)
            if (t.at(k) >= options.start && t.at(k) <= options.end) {
                idx.append(k);
                lo = std::min(lo, y.at(k));
                hi = std::max(hi, y.at(k));
            }
        painter.setPen(QPen(Qt::black, 0.8 * unit));
        painter.drawLine(plot.bottomLeft(), plot.bottomRight());
        if (idx.size() < 2 || hi <= lo) {
            painter.setPen(QColor(150, 150, 150));
            painter.drawText(plot, Qt::AlignCenter, QCoreApplication::translate("ChromatogramGridRenderer", "sem sinal"));
            continue;
        }
        auto map = [&](double tt, double yy) {
            return QPointF(plot.left() + (tt - options.start) / (options.end - options.start) * plot.width(),
                plot.bottom() - (yy - lo) / (hi - lo) * plot.height() * 0.95);
        };
        if (options.showPeaks) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(44, 160, 44, 110));
            for (const auto &pk : e.peaks) {
                QPolygonF poly;
                QPointF first, last;
                for (int k : idx)
                    if (t.at(k) >= pk.first && t.at(k) <= pk.second) {
                        const QPointF p = map(t.at(k), y.at(k));
                        if (poly.isEmpty())
                            first = p;
                        last = p;
                        poly << p;
                    }
                if (poly.size() >= 2) {
                    poly << last << first;  // base reta vale a vale, como na integracao
                    painter.drawPolygon(poly);
                }
            }
        }
        QPainterPath path(map(t.at(idx.first()), y.at(idx.first())));
        for (int k : idx)
            path.lineTo(map(t.at(k), y.at(k)));
        painter.setPen(QPen(Qt::black, 0.7 * unit));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
        painter.setPen(QColor(90, 90, 90));
        const double span = options.end - options.start;
        const double step = span > 30 ? 10 : span > 12 ? 5 : span > 5 ? 2 : 1;
        for (double tick = std::ceil(options.start / step) * step; tick <= options.end; tick += step) {
            const double px = map(tick, lo).x();
            painter.drawLine(QPointF(px, plot.bottom()), QPointF(px, plot.bottom() + 3 * unit));
            painter.drawText(QRectF(px - 20 * unit, plot.bottom() + 3 * unit, 40 * unit, 13 * unit), Qt::AlignCenter, QString::number(tick));
        }
    }
    painter.restore();
}

QColor ChromatogramGridRenderer::overlayColor(int index)
{
    // Okabe-Ito (distinguivel por daltonicos) + tons extras para passar de 8.
    static const QVector<QColor> palette = {QColor(0, 114, 178), QColor(213, 94, 0), QColor(0, 158, 115),
        QColor(204, 121, 167), QColor(230, 159, 0), QColor(86, 180, 233), QColor(240, 228, 66), QColor(0, 0, 0),
        QColor(128, 0, 128), QColor(139, 69, 19), QColor(0, 128, 128), QColor(255, 20, 147)};
    return palette.at(index % palette.size());
}

double ChromatogramGridRenderer::overlayHeight(int count, bool stacked)
{
    return stacked ? 120 + std::max(count, 1) * 38.0 : 420.0;
}

void ChromatogramGridRenderer::paintOverlay(QPainter &painter, const QRectF &rect, const QVector<GridEntry> &entries,
    const OverlayOptions &options)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect, Qt::white);
    const double unit = std::max(0.6, rect.width() / 900.0);
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(13 * unit));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(Qt::black);
    painter.drawText(QRectF(rect.left() + 8 * unit, rect.top(), rect.width(), 26 * unit), Qt::AlignVCenter, options.title);

    const double left = rect.left() + (options.normalization == OverlayOptions::Absolute && !options.stacked ? 56 : 14) * unit;
    const QRectF plot(left, rect.top() + 34 * unit, rect.right() - left - 14 * unit, rect.height() - 34 * unit - 28 * unit);
    const double span = std::max(options.end - options.start, 0.1);

    // Janela de cada perfil e escala vertical.
    struct Trace { QVector<QPointF> pts; double lo, hi; };
    QVector<Trace> traces;
    double globalHi = 0.0;
    for (const GridEntry &e : entries) {
        Trace tr{{}, 1e300, -1e300};
        const QVector<double> &t = e.chromatogram.time;
        const QVector<double> y = e.chromatogram.channels.value(options.channel);
        for (int k = 0; k < t.size() && k < y.size(); ++k)
            if (t.at(k) >= options.start && t.at(k) <= options.end) {
                tr.pts.append(QPointF(t.at(k), y.at(k)));
                tr.lo = std::min(tr.lo, y.at(k));
                tr.hi = std::max(tr.hi, y.at(k));
            }
        if (tr.pts.size() >= 2)
            globalHi = std::max(globalHi, tr.hi - tr.lo);
        traces.append(tr);
    }

    painter.setPen(QPen(Qt::black, 0.8 * unit));
    painter.drawLine(plot.bottomLeft(), plot.bottomRight());
    font.setPixelSize(static_cast<int>(10 * unit));
    font.setBold(false);
    painter.setFont(font);
    painter.setPen(QColor(90, 90, 90));
    const double step = span > 30 ? 10 : span > 12 ? 5 : span > 5 ? 2 : span > 2 ? 1 : 0.5;
    for (double tick = std::ceil(options.start / step) * step; tick <= options.end + 1e-9; tick += step) {
        const double px = plot.left() + (tick - options.start) / span * plot.width();
        painter.drawLine(QPointF(px, plot.bottom()), QPointF(px, plot.bottom() + 3 * unit));
        painter.drawText(QRectF(px - 20 * unit, plot.bottom() + 3 * unit, 40 * unit, 13 * unit), Qt::AlignCenter,
            QString::number(tick));
    }
    painter.drawText(QRectF(plot.left(), plot.bottom() + 15 * unit, plot.width(), 13 * unit), Qt::AlignCenter,
        QCoreApplication::translate("ChromatogramGridRenderer", "tempo de retenção (min)"));

    const int n = traces.size();
    const double lane = options.stacked && n > 1 ? plot.height() / (n + 1.5) : 0.0;  // cascata: degrau por perfil
    // Eixo vertical do sinal bruto (so sobreposicao sem normalizar).
    if (options.normalization == OverlayOptions::Absolute && !options.stacked && globalHi > 0) {
        painter.setPen(QColor(90, 90, 90));
        painter.drawLine(plot.topLeft(), plot.bottomLeft());
        for (int i = 0; i <= 4; ++i) {
            const double v = globalHi * i / 4.0;
            const double py = plot.bottom() - i / 4.0 * plot.height() * 0.95;
            painter.drawLine(QPointF(plot.left() - 3 * unit, py), QPointF(plot.left(), py));
            painter.drawText(QRectF(rect.left(), py - 7 * unit, plot.left() - rect.left() - 5 * unit, 14 * unit),
                Qt::AlignRight | Qt::AlignVCenter, QString::number(v, 'g', 3));
        }
    }
    for (int i = 0; i < n; ++i) {
        const Trace &tr = traces.at(i);
        if (tr.pts.size() < 2 || tr.hi <= tr.lo)
            continue;
        const double scale = options.normalization == OverlayOptions::Absolute ? globalHi : (tr.hi - tr.lo);
        // Cascata: o primeiro perfil no alto, cada um um degrau abaixo.
        const double base = options.stacked ? plot.top() + (i + 1.5) * lane : plot.bottom();
        const double height = options.stacked ? lane * 1.9 : plot.height() * 0.95;
        QPainterPath path;
        for (int k = 0; k < tr.pts.size(); ++k) {
            const QPointF p(plot.left() + (tr.pts.at(k).x() - options.start) / span * plot.width(),
                base - (tr.pts.at(k).y() - tr.lo) / scale * height);
            if (k == 0)
                path.moveTo(p);
            else
                path.lineTo(p);
        }
        const QColor color = overlayColor(i);
        painter.setPen(QPen(color, (options.stacked ? 0.9 : 1.1) * unit));
        painter.setBrush(Qt::NoBrush);
        painter.setClipRect(plot.adjusted(0, -2 * unit, 0, 2 * unit));
        painter.drawPath(path);
        painter.setClipping(false);
        if (options.stacked) {  // nome ao lado do perfil
            painter.setPen(color);
            painter.drawText(QRectF(plot.left(), base - 16 * unit - (tr.hi - tr.lo > 0 ? (tr.pts.last().y() - tr.lo) / scale * height : 0), plot.width() - 4 * unit, 14 * unit),
                Qt::AlignRight | Qt::AlignVCenter, entries.at(i).name);
        }
    }
    if (!options.stacked) {  // legenda no canto superior direito
        font.setBold(true);
        painter.setFont(font);
        double y = plot.top() + 4 * unit;
        for (int i = 0; i < n; ++i, y += 14 * unit) {
            const QString name = entries.at(i).name;
            const double tw = painter.fontMetrics().horizontalAdvance(name);
            const double x = plot.right() - tw - 22 * unit;
            painter.fillRect(QRectF(x, y + 3 * unit, 14 * unit, 3 * unit), overlayColor(i));
            painter.setPen(overlayColor(i));
            painter.drawText(QPointF(x + 18 * unit, y + 9 * unit), name);
        }
    }
    painter.restore();
}

void ChromatogramGridRenderer::paintPhotos(QPainter &painter, const QRectF &rect, const QVector<GridEntry> &entries,
    int columns, const QString &title)
{
    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.fillRect(rect, Qt::white);
    const double unit = std::max(0.6, rect.width() / 900.0);
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(13 * unit));
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRectF(rect.left() + 8 * unit, rect.top(), rect.width(), 26 * unit), Qt::AlignVCenter, title);
    columns = std::max(1, columns);
    const int rows = (entries.size() + columns - 1) / columns;
    const QRectF area = rect.adjusted(0, 28 * unit, 0, 0);
    const double w = area.width() / columns, h = rows > 0 ? area.height() / rows : 0;
    font.setPixelSize(static_cast<int>(10.5 * unit));
    painter.setFont(font);
    for (int i = 0; i < entries.size(); ++i) {
        const GridEntry &e = entries.at(i);
        const QRectF cell(area.left() + (i % columns) * w, area.top() + (i / columns) * h, w, h);
        const QRectF box = cell.adjusted(4 * unit, 4 * unit, -4 * unit, -20 * unit);
        if (e.photo.isNull()) {
            painter.fillRect(box, QColor(238, 238, 238));
            painter.setPen(QColor(140, 140, 140));
            painter.drawText(box, Qt::AlignCenter, QCoreApplication::translate("ChromatogramGridRenderer", "sem foto"));
        } else if (e.wholePhoto) {
            const QSizeF fit = QSizeF(e.photo.size()).scaled(box.size(), Qt::KeepAspectRatio);
            painter.drawImage(QRectF(box.center().x() - fit.width() / 2, box.center().y() - fit.height() / 2,
                                  fit.width(), fit.height()),
                e.photo);
        } else {
            // Recorte quadrado central, como a grade de fotos do artigo.
            const int side = std::min(e.photo.width(), e.photo.height());
            const QRect source((e.photo.width() - side) / 2, (e.photo.height() - side) / 2, side, side);
            const double s = std::min(box.width(), box.height());
            painter.drawImage(QRectF(box.center().x() - s / 2, box.center().y() - s / 2, s, s), e.photo, source);
        }
        painter.setPen(e.color);
        painter.drawText(QRectF(cell.left(), box.bottom() + 2 * unit, cell.width(), 16 * unit), Qt::AlignCenter, e.name);
    }
    painter.restore();
}
