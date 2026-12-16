// Radar e diagrama ternario de FigureRenderer. Separado de
// FigureRenderer.cpp so por tamanho de arquivo.
#include "FigureRenderer.h"

#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>
#include <cmath>

// Radar no formato da Fig. 5 do artigo (fmsb::radarchart): escala unica
// de 0 ao maximo arredondado para cima em 0,2; valor ausente desenhado em
// 0; amostras do grupo em cor cheia, referencias em preto tracejado.
// focusGroup >= 0: so aquele grupo + os grupos de referencia.
void FigureRenderer::paintRadar(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
    double unit, int focusGroup)
{
    const int n = panel.axes.size();
    if (n < 3)
        return;
    auto drawn = [&](int g) { return focusGroup < 0 || g == focusGroup || data.groups.at(g).isReference; };
    double top = 0;
    for (int g = 0; g < data.groups.size(); ++g) {
        if (!drawn(g))
            continue;
        for (int oil : data.groups.at(g).oilIds)
            for (const QString &axis : panel.axes) {
                const double v = data.value(oil, axis);
                if (std::isfinite(v))
                    top = std::max(top, v);
            }
    }
    top = top > 0 ? std::ceil(top * 5) / 5 : 1.0;

    // Raio pelo espaco que sobra depois dos rotulos (largura do maior a
    // esquerda/direita, duas linhas em cima/embaixo), nao por margem fixa -
    // com 12+ eixos e rotulos longos ("C29aa 20S/(20S+20R)") a margem fixa
    // deixava os rotulos vizinhos um em cima do outro.
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(11 * unit));
    painter.setFont(font);
    const QFontMetricsF fm(font);
    const double maxLabelWidth = std::min(130 * unit, [&] {
        double widest = 0;
        for (const QString &axis : panel.axes)
            widest = std::max(widest, fm.horizontalAdvance(axis));
        return widest;
    }());
    const double gap = 6 * unit;
    const double radius = std::max(20 * unit,
        std::min(rect.width() / 2 - maxLabelWidth - gap, rect.height() / 2 - 2 * fm.height() - gap));
    const QPointF c = rect.center();
    auto at = [&](int i, double frac) {
        const double angle = -M_PI / 2 + 2 * M_PI * i / n;
        return c + QPointF(std::cos(angle), std::sin(angle)) * radius * frac;
    };
    painter.setPen(QPen(QColor(200, 200, 200), 0.8 * unit));
    painter.setBrush(Qt::NoBrush);
    for (int ring = 1; ring <= 4; ++ring) {
        QPolygonF poly;
        for (int i = 0; i < n; ++i)
            poly << at(i, ring / 4.0);
        painter.drawPolygon(poly);
    }
    for (int i = 0; i < n; ++i) {
        painter.setPen(QPen(QColor(200, 200, 200), 0.8 * unit));
        painter.drawLine(c, at(i, 1));
        // Rotulo ancorado para fora do circulo: a direita comeca no ponto,
        // a esquerda termina nele, em cima/embaixo centralizado - assim
        // cresce para longe do radar e dos vizinhos em vez de centrado
        // por cima deles.
        const double angle = -M_PI / 2 + 2 * M_PI * i / n;
        const double cx = std::cos(angle), cy = std::sin(angle);
        const QPointF lp = at(i, 1.0 + gap / radius);
        Qt::Alignment align;
        double left;
        if (cx > 0.1) {
            align = Qt::AlignLeft;
            left = lp.x();
        } else if (cx < -0.1) {
            align = Qt::AlignRight;
            left = lp.x() - maxLabelWidth;
        } else {
            align = Qt::AlignHCenter;
            left = lp.x() - maxLabelWidth / 2;
        }
        const double boxH = 2 * fm.height();
        double topY;
        if (cy < -0.5) {
            align |= Qt::AlignBottom;
            topY = lp.y() - boxH;
        } else if (cy > 0.5) {
            align |= Qt::AlignTop;
            topY = lp.y();
        } else {
            align |= Qt::AlignVCenter;
            topY = lp.y() - boxH / 2;
        }
        painter.setPen(QColor(40, 40, 40));
        painter.drawText(QRectF(left, topY, maxLabelWidth, boxH), align | Qt::TextWordWrap, panel.axes.at(i));
    }
    font.setPixelSize(static_cast<int>(9 * unit));
    painter.setFont(font);
    painter.setPen(QColor(120, 120, 120));
    for (int ring = 1; ring <= 4; ++ring)
        painter.drawText(at(0, ring / 4.0) + QPointF(3 * unit, 10 * unit), QString::number(top * ring / 4, 'g', 3));

    for (int g = data.groups.size() - 1; g >= 0; --g) {
        if (!drawn(g))
            continue;
        const auto &group = data.groups.at(g);
        const QColor color = group.isReference ? QColor(Qt::black) : group.color;
        painter.setPen(QPen(color, (group.isReference ? 1.6 : 1.2) * unit, group.isReference ? Qt::DashLine : Qt::SolidLine));
        for (int oil : group.oilIds) {
            QPolygonF poly;
            bool any = false;
            for (int i = 0; i < n; ++i) {
                double v = data.value(oil, panel.axes.at(i));
                any = any || std::isfinite(v);
                v = std::isfinite(v) ? std::min(v, top) : 0.0;
                poly << at(i, v / top);
            }
            if (any)
                painter.drawPolygon(poly);
        }
    }
}

// Ternario dos esteranos regulares: vertice de cima = axes[0] (C27),
// esquerda = axes[1] (C28), direita = axes[2] (C29), como na figura do
// artigo (Nascimento et al. 2025).
void FigureRenderer::paintTernary(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
    double unit)
{
    if (panel.axes.size() != 3)
        return;
    const double side = std::min(rect.width() - 40 * unit, (rect.height() - 40 * unit) / 0.866);
    const QPointF left(rect.center().x() - side / 2, rect.center().y() + side * 0.433);
    const QPointF right = left + QPointF(side, 0), topV = left + QPointF(side / 2, -side * 0.866);
    auto map = [&](double a, double b, double cc) {  // fracoes de topo, esquerda, direita
        return topV * a + left * b + right * cc;
    };
    painter.setPen(QPen(QColor(225, 225, 225), 0.8 * unit));
    for (int k = 1; k < 10; ++k) {
        const double f = k / 10.0;
        painter.drawLine(map(f, 1 - f, 0), map(f, 0, 1 - f));
        painter.drawLine(map(0, f, 1 - f), map(1 - f, f, 0));
        painter.drawLine(map(1 - f, 0, f), map(0, 1 - f, f));
    }
    painter.setPen(QPen(QColor(70, 70, 70), 1.2 * unit));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(QPolygonF({left, right, topV}));
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(12 * unit));
    painter.setFont(font);
    const QStringList labels = panel.axisLabels.size() == 3 ? panel.axisLabels : panel.axes;
    painter.drawText(QRectF(topV.x() - 60 * unit, topV.y() - 20 * unit, 120 * unit, 16 * unit), Qt::AlignCenter, labels.at(0));
    painter.drawText(QRectF(left.x() - 70 * unit, left.y() + 2 * unit, 120 * unit, 16 * unit), Qt::AlignCenter, labels.at(1));
    painter.drawText(QRectF(right.x() - 50 * unit, right.y() + 2 * unit, 120 * unit, 16 * unit), Qt::AlignCenter, labels.at(2));
    for (int g = data.groups.size() - 1; g >= 0; --g) {
        const auto &group = data.groups.at(g);
        for (int oil : group.oilIds) {
            const double a = data.value(oil, panel.axes.at(0)), b = data.value(oil, panel.axes.at(1)),
                         cc = data.value(oil, panel.axes.at(2));
            const double s = a + b + cc;
            if (!std::isfinite(s) || s <= 0)
                continue;
            const QPointF p = map(a / s, b / s, cc / s);
            drawMarker(painter, p, 9 * unit, markerShape(data, g), group.isReference ? QColor(Qt::black) : group.color);
            if (data.showLabels) {
                painter.setPen(QColor(60, 60, 60));
                painter.drawText(p + QPointF(6 * unit, -4 * unit), data.names.value(oil));
            }
        }
    }
}
