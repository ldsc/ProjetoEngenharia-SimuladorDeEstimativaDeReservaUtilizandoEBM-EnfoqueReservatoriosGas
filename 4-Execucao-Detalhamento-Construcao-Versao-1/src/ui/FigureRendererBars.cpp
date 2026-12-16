// Barras por amostra (ex.: Rc da MPI-1) e pontos por grupo com a faixa das
// referencias (Fig. 7 do artigo, Trindade et al. 1995) de FigureRenderer.
// Separado de FigureRenderer.cpp so por tamanho de arquivo.
#include "FigureAxis.h"
#include "FigureRenderer.h"

#include <QPainter>

namespace {
void drawYAxis(QPainter &painter, const QRectF &plot, const QRectF &rect, const FigureAxis &ay, const QString &label,
    double unit)
{
    painter.setPen(QPen(Qt::black, unit));
    painter.drawLine(plot.bottomLeft(), plot.topLeft());
    painter.drawLine(plot.bottomLeft(), plot.bottomRight());
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(10.5 * unit));
    painter.setFont(font);
    for (double t : ay.ticks()) {
        const double py = plot.bottom() - ay.fraction(t) * plot.height();
        painter.drawLine(QPointF(plot.left() - 4 * unit, py), QPointF(plot.left(), py));
        painter.drawText(QRectF(plot.left() - 50 * unit, py - 7 * unit, 44 * unit, 14 * unit),
            Qt::AlignRight | Qt::AlignVCenter, FigureAxis::label(t));
    }
    font.setPixelSize(static_cast<int>(12 * unit));
    painter.setFont(font);
    painter.save();
    painter.translate(rect.left() + 8 * unit, plot.center().y());
    painter.rotate(-90);
    painter.drawText(QRectF(-plot.height() / 2, -8 * unit, plot.height(), 18 * unit), Qt::AlignCenter, label);
    painter.restore();
}

FigureAxis yAxisFor(const PanelSpec &panel, const QVector<double> &values)
{
    FigureAxis ay = FigureAxis::fromValues(values, panel.logY);
    if (!panel.logY && !panel.yMin && ay.min > 0)
        ay.min = 0;
    if (panel.yMin) ay.min = *panel.yMin;
    if (panel.yMax) ay.max = *panel.yMax;
    return ay;
}
}

void FigureRenderer::paintBars(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
    double unit)
{
    struct Bar { QString name; double value; QColor color; };
    QVector<Bar> bars;
    QVector<double> values;
    for (const auto &g : data.groups)  // referencias primeiro, como no artigo
        if (g.isReference)
            for (int oil : g.oilIds)
                bars.append({data.names.value(oil), data.value(oil, panel.y) * panel.scale, Qt::black});
    for (const auto &g : data.groups)
        if (!g.isReference)
            for (int oil : g.oilIds)
                bars.append({data.names.value(oil), data.value(oil, panel.y) * panel.scale, g.color});
    for (const Bar &b : bars)
        values.append(b.value);
    const FigureAxis ay = yAxisFor(panel, values);
    const QRectF plot = rect.adjusted(58 * unit, 6 * unit, -10 * unit, -90 * unit);
    const double w = plot.width() / std::max<int>(1, bars.size());
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(std::min(10.0, w / unit * 0.8) * unit));
    for (int i = 0; i < bars.size(); ++i) {
        const Bar &b = bars.at(i);
        const double x = plot.left() + i * w;
        if (std::isfinite(b.value) && ay.contains(std::max(b.value, ay.min))) {
            const double y = plot.bottom() - std::clamp(ay.fraction(b.value), 0.0, 1.0) * plot.height();
            painter.fillRect(QRectF(x + w * 0.12, y, w * 0.76, plot.bottom() - y), b.color);
        }
        painter.save();
        painter.setFont(font);
        painter.setPen(Qt::black);
        painter.translate(x + w / 2, plot.bottom() + 4 * unit);
        painter.rotate(-90);
        painter.drawText(QRectF(-84 * unit, -w / 2, 84 * unit, w), Qt::AlignRight | Qt::AlignVCenter, b.name);
        painter.restore();
    }
    drawYAxis(painter, plot, rect, ay, panel.yLabel.isEmpty() ? panel.y : panel.yLabel, unit);
}

void FigureRenderer::paintStrip(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
    double unit)
{
    QVector<double> values, refValues;
    for (const auto &g : data.groups)
        for (int oil : g.oilIds) {
            const double v = data.value(oil, panel.y) * panel.scale;
            values.append(v);
            if (g.isReference && std::isfinite(v))
                refValues.append(v);
        }
    const FigureAxis ay = yAxisFor(panel, values);
    const QRectF plot = rect.adjusted(58 * unit, 6 * unit, -10 * unit, -34 * unit);
    auto py = [&](double v) { return plot.bottom() - std::clamp(ay.fraction(v), 0.0, 1.0) * plot.height(); };
    if (panel.referenceBand && !refValues.isEmpty()) {
        const auto [lo, hi] = std::minmax_element(refValues.begin(), refValues.end());
        painter.fillRect(QRectF(plot.left(), py(*hi), plot.width(), py(*lo) - py(*hi)), QColor(225, 225, 225));
    }
    for (const PlotDecoration &d : panel.decorations)
        if (d.kind == PlotDecoration::HLine && ay.contains(d.a)) {
            painter.setPen(QPen(d.color, unit, Qt::DashLine));
            painter.drawLine(QPointF(plot.left(), py(d.a)), QPointF(plot.right(), py(d.a)));
        }
    const int n = data.groups.size();
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(10.5 * unit));
    painter.setFont(font);
    for (int g = 0; g < n; ++g) {
        const auto &group = data.groups.at(g);
        const double cx = plot.left() + (g + 0.5) * plot.width() / n;
        int k = 0;
        for (int oil : group.oilIds) {
            const double v = data.value(oil, panel.y) * panel.scale;
            if (!ay.contains(v))
                continue;
            const double jitter = ((k++ * 37) % 11 - 5) / 5.0 * 0.18 * plot.width() / n;  // deterministico
            drawMarker(painter, QPointF(cx + jitter, py(v)), 8 * unit, markerShape(data, g),
                group.isReference ? QColor(Qt::black) : group.color);
        }
        painter.setPen(Qt::black);
        painter.drawText(QRectF(cx - plot.width() / n / 2, plot.bottom() + 3 * unit, plot.width() / n, 28 * unit),
            Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, group.name);
    }
    drawYAxis(painter, plot, rect, ay, panel.yLabel.isEmpty() ? panel.y : panel.yLabel, unit);
}
