// Dispersao (crossplots com campos da literatura) de FigureRenderer.
// Separado de FigureRenderer.cpp so por tamanho de arquivo.
#include "FigureAxis.h"
#include "FigureRenderer.h"

#include <QCoreApplication>
#include <QPainter>
#include <QPainterPath>

namespace {
// Curva suave pelos pontos lidos a mao (Catmull-Rom), como a spline de
// make_fig_fontes.py.
QPainterPath smoothPath(const QVector<QPointF> &p)
{
    QPainterPath path(p.first());
    if (p.size() < 3) {
        for (int i = 1; i < p.size(); ++i)
            path.lineTo(p.at(i));
        return path;
    }
    for (int i = 0; i < p.size() - 1; ++i) {
        const QPointF p0 = p.at(std::max(i - 1, 0)), p1 = p.at(i), p2 = p.at(i + 1),
                      p3 = p.at(std::min(i + 2, static_cast<int>(p.size()) - 1));
        path.cubicTo(p1 + (p2 - p0) / 6.0, p2 - (p3 - p1) / 6.0, p2);
    }
    return path;
}

void drawArrowHead(QPainter &painter, const QPointF &from, const QPointF &to, double size)
{
    const QPointF d = to - from;
    const double len = std::hypot(d.x(), d.y());
    if (len < 1e-6)
        return;
    const QPointF u = d / len, n(-u.y(), u.x());
    painter.drawLine(to, to - u * size + n * size * 0.5);
    painter.drawLine(to, to - u * size - n * size * 0.5);
}
}

void FigureRenderer::paintScatter(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
    double unit)
{
    QVector<double> xs, ys;
    for (const auto &g : data.groups)
        for (int oil : g.oilIds) {
            const double x = data.value(oil, panel.x) * panel.scale, y = data.value(oil, panel.y) * panel.scale;
            if (std::isfinite(x) && std::isfinite(y)) {
                xs.append(x);
                ys.append(y);
            }
        }
    FigureAxis ax = FigureAxis::fromValues(xs, panel.logX), ay = FigureAxis::fromValues(ys, panel.logY);
    if (panel.xMin) ax.min = *panel.xMin;
    if (panel.xMax) ax.max = *panel.xMax;
    if (panel.yMin) ay.min = *panel.yMin;
    if (panel.yMax) ay.max = *panel.yMax;

    const QRectF plot = rect.adjusted(58 * unit, 6 * unit, -10 * unit, -44 * unit);
    auto map = [&](double x, double y) {
        return QPointF(plot.left() + ax.fraction(x) * plot.width(), plot.bottom() - ay.fraction(y) * plot.height());
    };
    painter.save();
    painter.setClipRect(plot);
    QFont small = painter.font();
    small.setPixelSize(static_cast<int>(10 * unit));
    painter.setFont(small);
    for (const PlotDecoration &d : panel.decorations) {
        QColor c = d.color;
        painter.setPen(QPen(c, 1.1 * unit, d.dashed ? Qt::DashLine : Qt::SolidLine));
        painter.setBrush(Qt::NoBrush);
        switch (d.kind) {
        case PlotDecoration::HLine:
            painter.drawLine(map(ax.min, d.a), map(ax.max, d.a));
            break;
        case PlotDecoration::VLine:
            painter.drawLine(map(d.a, ay.min), map(d.a, ay.max));
            break;
        case PlotDecoration::HBand:
        case PlotDecoration::VBand: {
            const QRectF band = d.kind == PlotDecoration::HBand ? QRectF(map(ax.min, d.b), map(ax.max, d.a))
                                                                : QRectF(map(d.a, ay.max), map(d.b, ay.min));
            painter.fillRect(band.normalized(), c);
            break;
        }
        case PlotDecoration::FilledRect:
            painter.fillRect(QRectF(map(d.points.at(0).x(), d.points.at(1).y()), map(d.points.at(1).x(), d.points.at(0).y())).normalized(), c);
            break;
        case PlotDecoration::Rect:
            painter.drawRect(QRectF(map(d.points.at(0).x(), d.points.at(1).y()), map(d.points.at(1).x(), d.points.at(0).y())).normalized());
            break;
        case PlotDecoration::Curve:
        case PlotDecoration::Polyline: {
            QVector<QPointF> pts;
            for (const QPointF &p : d.points)
                pts.append(map(p.x(), p.y()));
            painter.drawPath(d.kind == PlotDecoration::Curve ? smoothPath(pts) : [&] {
                QPainterPath path(pts.first());
                for (const QPointF &p : pts) path.lineTo(p);
                return path; }());
            break;
        }
        case PlotDecoration::Arrow: {
            const QPointF a = map(d.points.at(0).x(), d.points.at(0).y()), b = map(d.points.at(1).x(), d.points.at(1).y());
            painter.drawLine(a, b);
            drawArrowHead(painter, a, b, 7 * unit);
            drawArrowHead(painter, b, a, 7 * unit);
            break;
        }
        case PlotDecoration::Text: {
            const QPointF p = map(d.points.at(0).x(), d.points.at(0).y());
            painter.setPen(c);
            painter.drawText(QRectF(p.x() - 120 * unit, p.y() - 30 * unit, 240 * unit, 60 * unit), Qt::AlignCenter, d.text);
            break;
        }
        }
    }

    int outside = 0;
    for (int gi = data.groups.size() - 1; gi >= 0; --gi) {  // referencias por baixo
        const auto &g = data.groups.at(gi);
        const QColor color = g.isReference ? QColor(Qt::black) : g.color;
        for (int oil : g.oilIds) {
            const double x = data.value(oil, panel.x) * panel.scale, y = data.value(oil, panel.y) * panel.scale;
            if (!std::isfinite(x) || !std::isfinite(y))
                continue;
            if (!ax.contains(x) || !ay.contains(y)) {
                ++outside;
                continue;
            }
            const QPointF p = map(x, y);
            const QSet<QString> est = data.estimated.value(oil);
            drawMarker(painter, p, 9 * unit, markerShape(data, gi), color, est.contains(panel.x) || est.contains(panel.y));
            if (data.showLabels) {
                painter.setPen(QColor(60, 60, 60));
                painter.drawText(p + QPointF(6 * unit, -4 * unit), data.names.value(oil));
            }
        }
    }
    painter.restore();

    // Eixos (sem moldura em cima/direita, como no artigo).
    painter.setPen(QPen(Qt::black, 1.0 * unit));
    painter.drawLine(plot.bottomLeft(), plot.bottomRight());
    painter.drawLine(plot.bottomLeft(), plot.topLeft());
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(10.5 * unit));
    painter.setFont(font);
    for (double t : ax.ticks()) {
        const double px = map(t, ay.min).x();
        painter.drawLine(QPointF(px, plot.bottom()), QPointF(px, plot.bottom() + 4 * unit));
        painter.drawText(QRectF(px - 30 * unit, plot.bottom() + 5 * unit, 60 * unit, 14 * unit), Qt::AlignCenter, FigureAxis::label(t));
    }
    for (double t : ay.ticks()) {
        const double py = map(ax.min, t).y();
        painter.drawLine(QPointF(plot.left() - 4 * unit, py), QPointF(plot.left(), py));
        painter.drawText(QRectF(plot.left() - 50 * unit, py - 7 * unit, 44 * unit, 14 * unit), Qt::AlignRight | Qt::AlignVCenter, FigureAxis::label(t));
    }
    font.setPixelSize(static_cast<int>(12 * unit));
    painter.setFont(font);
    painter.drawText(QRectF(plot.left(), plot.bottom() + 22 * unit, plot.width(), 18 * unit), Qt::AlignCenter,
        panel.xLabel.isEmpty() ? panel.x : panel.xLabel);
    painter.save();
    painter.translate(rect.left() + 8 * unit, plot.center().y());
    painter.rotate(-90);
    painter.drawText(QRectF(-plot.height() / 2, -8 * unit, plot.height(), 18 * unit), Qt::AlignCenter,
        panel.yLabel.isEmpty() ? panel.y : panel.yLabel);
    painter.restore();
    if (outside > 0) {
        font.setPixelSize(static_cast<int>(9.5 * unit));
        painter.setFont(font);
        painter.setPen(QColor(120, 120, 120));
        painter.drawText(plot.adjusted(0, 2 * unit, -2 * unit, 0), Qt::AlignTop | Qt::AlignRight,
            QCoreApplication::translate("FigureRenderer", "%1 fora dos eixos").arg(outside));
    }
}
