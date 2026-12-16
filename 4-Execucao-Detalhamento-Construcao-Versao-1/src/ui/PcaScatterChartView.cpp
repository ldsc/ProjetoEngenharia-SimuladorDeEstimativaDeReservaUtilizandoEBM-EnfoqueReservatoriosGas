#include "PcaScatterChartView.h"

#include "StyleManager.h"
#include "ThemeManager.h"

#include <QChart>
#include <QCursor>
#include <QLegend>
#include <QPainter>
#include <QScatterSeries>
#include <QToolTip>
#include <QValueAxis>

#include <algorithm>
#include <limits>

PcaScatterChartView::PcaScatterChartView(QWidget *parent)
    : QChartView(parent)
{
    setRenderHint(QPainter::Antialiasing);
    setMinimumHeight(360);
    clearChart();
}

void PcaScatterChartView::setPoints(const QVector<Point> &points, const QString &pc1AxisTitle,
    const QString &pc2AxisTitle)
{
    // setChart() nao deleta o QChart anterior - mesmo cuidado de
    // DistributionChartView.h.
    QChart *oldChart = chart();
    m_namesBySeries.clear();

    // Uma serie por grupo (tipo) - mantem a ordem de primeira aparicao
    // pra legenda ficar estavel entre recalculos.
    QVector<QString> groupOrder;
    QMap<QString, QScatterSeries *> seriesByGroup;

    double minX = std::numeric_limits<double>::max();
    double maxX = std::numeric_limits<double>::lowest();
    double minY = std::numeric_limits<double>::max();
    double maxY = std::numeric_limits<double>::lowest();

    for (const Point &point : points) {
        if (!seriesByGroup.contains(point.colorGroup)) {
            auto *series = new QScatterSeries();
            series->setName(point.colorGroup.isEmpty() ? tr("(sem tipo)") : point.colorGroup);
            series->setColor(ThemeManager::colorForOilType(point.colorGroup));
            series->setMarkerSize(11.0);
            seriesByGroup.insert(point.colorGroup, series);
            groupOrder.append(point.colorGroup);
        }
        QScatterSeries *series = seriesByGroup.value(point.colorGroup);
        series->append(point.pc1, point.pc2);
        m_namesBySeries[series].append(point.name);

        minX = std::min(minX, point.pc1);
        maxX = std::max(maxX, point.pc1);
        minY = std::min(minY, point.pc2);
        maxY = std::max(maxY, point.pc2);
    }

    auto *newChart = new QChart();
    for (const QString &group : groupOrder) {
        QScatterSeries *series = seriesByGroup.value(group);
        newChart->addSeries(series);
        // hovered() so devolve a coordenada - acha o indice de volta em
        // series->points() (mesmos QPointF de append(), sem arredondar)
        // pra recuperar o nome da amostra e mostrar como tooltip.
        connect(series, &QScatterSeries::hovered, this,
            [this, series](const QPointF &point, bool state) {
                if (!state) {
                    QToolTip::hideText();
                    return;
                }
                const int index = series->points().indexOf(point);
                const QVector<QString> &names = m_namesBySeries.value(series);
                if (index >= 0 && index < names.size())
                    QToolTip::showText(QCursor::pos(), names.at(index), this);
            });
    }

    newChart->legend()->setVisible(!groupOrder.isEmpty());
    newChart->legend()->setAlignment(Qt::AlignBottom);

    // Margem de 10% pra nenhum ponto ficar colado na borda do grafico -
    // sem isso, o marcador de um extremo fica cortado pela metade.
    const double marginX = std::max(1.0, (maxX - minX) * 0.1);
    const double marginY = std::max(1.0, (maxY - minY) * 0.1);

    auto *axisX = new QValueAxis();
    axisX->setTitleText(pc1AxisTitle);
    if (!points.isEmpty())
        axisX->setRange(minX - marginX, maxX + marginX);
    newChart->addAxis(axisX, Qt::AlignBottom);

    auto *axisY = new QValueAxis();
    axisY->setTitleText(pc2AxisTitle);
    if (!points.isEmpty())
        axisY->setRange(minY - marginY, maxY + marginY);
    newChart->addAxis(axisY, Qt::AlignLeft);

    for (const QString &group : groupOrder) {
        QScatterSeries *series = seriesByGroup.value(group);
        series->attachAxis(axisX);
        series->attachAxis(axisY);
    }

    StyleManager::applyChartTheme(newChart);
    newChart->setAnimationOptions(QChart::SeriesAnimations);

    setChart(newChart);
    delete oldChart;
}

void PcaScatterChartView::clearChart(const QString &message)
{
    QChart *oldChart = chart();
    m_namesBySeries.clear();

    auto *newChart = new QChart();
    newChart->legend()->setVisible(false);
    newChart->setTitle(message.isEmpty()
        ? tr("Selecione ao menos 4 amostras e clique em \"Calcular PCA\"")
        : message);
    StyleManager::applyChartTheme(newChart);

    setChart(newChart);
    delete oldChart;
}
