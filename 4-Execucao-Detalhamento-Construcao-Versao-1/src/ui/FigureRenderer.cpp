#include "FigureRenderer.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <limits>

double PlotData::value(int oilId, const QString &ratio) const
{
    const auto oil = ratios.constFind(oilId);
    if (oil == ratios.constEnd())
        return std::numeric_limits<double>::quiet_NaN();
    if (ratio == QLatin1String("Ts/Tm")) {
        const double r = oil->value(QStringLiteral("Ts/(Ts+Tm)"), std::numeric_limits<double>::quiet_NaN());
        return (std::isfinite(r) && r < 1.0) ? r / (1.0 - r) : std::numeric_limits<double>::quiet_NaN();
    }
    return oil->value(ratio, std::numeric_limits<double>::quiet_NaN());
}

int FigureRenderer::cellCount(const FigureSpec &spec, const PlotData &data)
{
    int groups = 0;
    for (const auto &g : data.groups)
        groups += !g.isReference;
    int count = 0;
    for (const PanelSpec &p : spec.panels)
        count += p.kind == PanelSpec::RadarPerGroup ? std::max(groups, 1) : 1;
    return count;
}

QSizeF FigureRenderer::naturalSize(const FigureSpec &spec, const PlotData &data)
{
    const int cells = cellCount(spec, data);
    const bool perGroup = !spec.panels.isEmpty() && spec.panels.first().kind == PanelSpec::RadarPerGroup;
    const int columns = perGroup ? std::max<int>(1, spec.panels.size()) : std::max(1, spec.columns);
    const int rows = (cells + columns - 1) / columns;
    return QSizeF(columns >= 3 ? 1100 : 900, std::max(420, (columns >= 3 ? 330 : 400) * rows) + 40);
}

int FigureRenderer::markerShape(const PlotData &data, int groupIndex)
{
    if (data.groups.at(groupIndex).isReference)
        return 3;  // losango, como as referencias no artigo
    int order = 0;
    for (int i = 0; i < groupIndex; ++i)
        if (!data.groups.at(i).isReference)
            ++order;
    static const int kShapes[] = {0, 1, 2, 4, 5};
    return kShapes[order % 5];
}

void FigureRenderer::drawMarker(QPainter &painter, const QPointF &c, double s, int shape, const QColor &color,
    bool hollow)
{
    painter.setPen(QPen(color, std::max(1.0, s / 6)));
    painter.setBrush(hollow ? QBrush(Qt::white) : QBrush(color));
    const double r = s / 2;
    switch (shape) {
    case 0:
        painter.drawEllipse(c, r, r);
        break;
    case 1:
        painter.drawRect(QRectF(c.x() - r * 0.9, c.y() - r * 0.9, 1.8 * r * 0.9, 1.8 * r * 0.9));
        break;
    case 2:
        painter.drawPolygon(QPolygonF({c + QPointF(0, -r * 1.1), c + QPointF(r, r * 0.8), c + QPointF(-r, r * 0.8)}));
        break;
    case 3:
        painter.drawPolygon(QPolygonF({c + QPointF(0, -r * 1.1), c + QPointF(r, 0), c + QPointF(0, r * 1.1), c + QPointF(-r, 0)}));
        break;
    case 4:
        painter.drawPolygon(QPolygonF({c + QPointF(0, r * 1.1), c + QPointF(r, -r * 0.8), c + QPointF(-r, -r * 0.8)}));
        break;
    default:
        painter.drawLine(c + QPointF(-r, -r), c + QPointF(r, r));
        painter.drawLine(c + QPointF(-r, r), c + QPointF(r, -r));
    }
}

void FigureRenderer::paint(QPainter &painter, const QRectF &rect, const FigureSpec &spec, const PlotData &data)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect, Qt::white);
    const double unit = std::max(0.6, rect.width() / 900.0);

    // RadarPerGroup vira um painel por grupo que nao e' de referencia (cada
    // um com as referencias por baixo, como a Fig. 5 do artigo).
    struct Cell { const PanelSpec *panel; int focus; };
    QVector<Cell> cells;
    const bool perGroup = std::any_of(spec.panels.cbegin(), spec.panels.cend(),
        [](const PanelSpec &p) { return p.kind == PanelSpec::RadarPerGroup; });
    if (perGroup) {
        // Uma linha por grupo, uma coluna por familia (Fig. 5 do artigo).
        for (int g = 0; g < data.groups.size(); ++g)
            if (!data.groups.at(g).isReference)
                for (const PanelSpec &panel : spec.panels)
                    cells.append({&panel, g});
    } else {
        for (const PanelSpec &panel : spec.panels)
            cells.append({&panel, -1});
    }
    if (cells.isEmpty()) {
        painter.restore();
        return;
    }
    const double legendHeight = 34 * unit;
    const QRectF area(rect.left(), rect.top(), rect.width(), rect.height() - legendHeight);
    const int columns = perGroup && spec.panels.size() > 1 ? static_cast<int>(spec.panels.size())
                                                           : std::max(1, std::min(spec.columns, static_cast<int>(cells.size())));
    const int rows = (cells.size() + columns - 1) / columns;
    const double w = area.width() / columns, h = area.height() / rows;
    for (int i = 0; i < cells.size(); ++i) {
        const QRectF cellRect(area.left() + (i % columns) * w, area.top() + (i / columns) * h, w, h);
        PanelSpec panel = *cells.at(i).panel;
        const QString letter = QStringLiteral("(%1) ").arg(QChar(char16_t(u'a' + i)));
        if (cells.at(i).focus >= 0)
            panel.title = data.groups.at(cells.at(i).focus).name + QStringLiteral(" - ") + panel.title;
        panel.title = (cells.size() > 1 ? letter : QString()) + panel.title;
        paintPanel(painter, cellRect.adjusted(6 * unit, 4 * unit, -6 * unit, -4 * unit), panel, data, unit,
            cells.at(i).focus);
    }
    const bool radar = spec.panels.first().kind == PanelSpec::Radar || spec.panels.first().kind == PanelSpec::RadarPerGroup;
    paintLegend(painter, QRectF(rect.left(), rect.bottom() - legendHeight, rect.width(), legendHeight), data, unit, radar);
    painter.restore();
}

void FigureRenderer::paintPanel(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
    double unit, int focusGroup)
{
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(13 * unit));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(Qt::black);
    painter.drawText(rect.adjusted(0, 0, 0, -rect.height() + 18 * unit), Qt::AlignLeft | Qt::AlignVCenter, panel.title);
    font.setBold(false);
    painter.setFont(font);
    const QRectF body = rect.adjusted(0, 20 * unit, 0, 0);
    switch (panel.kind) {
    case PanelSpec::Scatter:
        paintScatter(painter, body, panel, data, unit);
        break;
    case PanelSpec::Ternary:
        paintTernary(painter, body, panel, data, unit);
        break;
    case PanelSpec::Radar:
    case PanelSpec::RadarPerGroup:
        paintRadar(painter, body, panel, data, unit, focusGroup);
        break;
    case PanelSpec::BarsBySample:
        paintBars(painter, body, panel, data, unit);
        break;
    case PanelSpec::StripByGroup:
        paintStrip(painter, body, panel, data, unit);
        break;
    }
}

void FigureRenderer::paintLegend(QPainter &painter, const QRectF &rect, const PlotData &data, double unit, bool lines)
{
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(12 * unit));
    painter.setFont(font);
    const QFontMetricsF fm(font);
    double total = 0;
    for (const auto &g : data.groups)
        total += 30 * unit + fm.horizontalAdvance(g.name);
    double x = rect.center().x() - total / 2;
    const double y = rect.center().y();
    for (int i = 0; i < data.groups.size(); ++i) {
        const auto &g = data.groups.at(i);
        const QColor color = g.isReference ? QColor(Qt::black) : g.color;
        if (lines) {
            painter.setPen(QPen(color, 2 * unit, g.isReference ? Qt::DashLine : Qt::SolidLine));
            painter.drawLine(QPointF(x, y), QPointF(x + 18 * unit, y));
        } else {
            drawMarker(painter, QPointF(x + 8 * unit, y), 9 * unit, markerShape(data, i), color);
        }
        painter.setPen(Qt::black);
        painter.drawText(QPointF(x + 22 * unit, y + fm.ascent() / 2 - 1), g.name);
        x += 30 * unit + fm.horizontalAdvance(g.name);
    }
}
