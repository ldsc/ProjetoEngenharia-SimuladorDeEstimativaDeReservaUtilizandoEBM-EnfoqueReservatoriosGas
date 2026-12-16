#include "PieChartView.h"

#include "StyleManager.h"

#include <QChart>
#include <QLegend>
#include <QLocale>
#include <QPainter>
#include <QPieSeries>
#include <QPieSlice>

PieChartView::PieChartView(QWidget *parent)
    : QChartView(new QChart(), parent)
{
    setRenderHint(QPainter::Antialiasing);
    setMinimumHeight(220);
}

void PieChartView::setDistribution(const QString &seriesTitle, const QMap<QString, int> &distribution,
    const std::function<QColor(const QString &)> &colorForLabel)
{
    // setChart() nao deleta o QChart anterior - mesmo cuidado de
    // DistributionChartView.h.
    QChart *oldChart = chart();

    // Rosca sem rotulo nas fatias: fatias finas (ex.: 1 combustivel e 2
    // derramados contra 115 naturais) punham os rotulos um em cima do
    // outro. Nome, quantidade e percentual vao para a legenda, que nunca
    // se sobrepoe.
    int total = 0;
    for (int count : distribution)
        total += count;
    auto *series = new QPieSeries();
    series->setHoleSize(0.45);
    for (auto it = distribution.constBegin(); it != distribution.constEnd(); ++it) {
        const QString name = it.key().isEmpty() ? tr("(sem valor)") : it.key();
        const double percent = total > 0 ? 100.0 * it.value() / total : 0.0;
        QPieSlice *slice = series->append(
            QStringLiteral("%1: %2 (%3%)").arg(name).arg(it.value()).arg(QLocale().toString(percent, 'f', percent < 10 ? 1 : 0)),
            it.value());
        slice->setLabelVisible(false);
        slice->setBorderColor(Qt::white);
        if (colorForLabel)
            slice->setBrush(colorForLabel(it.key()));
    }

    auto *newChart = new QChart();
    newChart->addSeries(series);
    newChart->setTitle(distribution.isEmpty() ? tr("%1 - sem dados ainda").arg(seriesTitle) : seriesTitle);
    newChart->legend()->setVisible(true);
    newChart->legend()->setAlignment(Qt::AlignRight);

    // applyChartTheme() so mexe em eixos e no chart em si - QPieSeries nao
    // usa QAbstractAxis, entao o loop de eixos la dentro simplesmente nao
    // encontra nada pra tema, sem problema.
    StyleManager::applyChartTheme(newChart);
    newChart->setAnimationOptions(QChart::SeriesAnimations);

    setChart(newChart);
    delete oldChart;
}
