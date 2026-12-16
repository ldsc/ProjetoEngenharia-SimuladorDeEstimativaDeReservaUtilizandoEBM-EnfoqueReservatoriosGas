// Grafico de barras agrupado de ComparisonWidget (Fase 9) - separado de
// ComparisonWidget.cpp so por tamanho de arquivo (convencoes do projeto), mesma classe.
#include "ComparisonWidget.h"

#include "Oil.h"
#include "StyleManager.h"

#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QChart>
#include <QChartView>
#include <QLegend>
#include <QValueAxis>

#include <algorithm>

namespace {
// Percentual de "value" em relacao ao maior dos dois (0 quando os dois sao
// 0/ausentes - nao ha "maior" nesse caso, e 0/0 seria indefinido).
double percentOfMax(double value, double otherValue)
{
    const double maxValue = std::max(value, otherValue);
    return maxValue > 0.0 ? (value / maxValue) * 100.0 : 0.0;
}
}

void ComparisonWidget::updateChart(const Oil &oilA, const Oil &oilB)
{
    // setChart() nao deleta o QChart anterior sozinho - ver
    // DistributionChartView.h pro mesmo cuidado.
    QChart *oldChart = m_chartView->chart();

    // apiGravity/depth ausentes (optional sem valor) viram 0 antes de
    // normalizar - mesma convencao de antes, so que agora em percentual.
    // Ano de descoberta fica fora do grafico (ver ComparisonWidget.h) - so
    // no texto de diferencas.
    const double apiA = oilA.apiGravity().value_or(0.0);
    const double apiB = oilB.apiGravity().value_or(0.0);
    const double depthA = oilA.depth().value_or(0.0);
    const double depthB = oilB.depth().value_or(0.0);

    auto *setA = new QBarSet(oilA.displayName());
    auto *setB = new QBarSet(oilB.displayName());
    *setA << percentOfMax(apiA, apiB) << percentOfMax(depthA, depthB);
    *setB << percentOfMax(apiB, apiA) << percentOfMax(depthB, depthA);

    auto *series = new QBarSeries();
    series->append(setA);
    series->append(setB);

    auto *newChart = new QChart();
    newChart->addSeries(series);
    // Sem titulo "A x B": a legenda ja nomeia as duas amostras, e com nomes
    // longos (ex.: oleos de referencia do Biomarker Guide) titulo + legenda
    // ocupavam quase toda a altura e espremiam as barras.
    newChart->legend()->setVisible(true);
    newChart->legend()->setAlignment(Qt::AlignBottom);

    auto *axisX = new QBarCategoryAxis();
    axisX->append({tr("Grau API"), tr("Profundidade")});
    newChart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    // Percentual do maior valor entre as 2 amostras em cada categoria
    // (nao o valor bruto) - API e profundidade tem escalas incompativeis
    // pra dividir o mesmo eixo linear (ver ComparisonWidget.h). Uma das
    // duas barras de cada categoria sempre chega a 100%.
    auto *axisY = new QValueAxis();
    axisY->setTitleText(tr("% do maior valor"));
    axisY->setLabelFormat(QStringLiteral("%d%%"));
    axisY->setRange(0, 100);
    newChart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    StyleManager::applyChartTheme(newChart);
    newChart->setAnimationOptions(QChart::SeriesAnimations);

    m_chartView->setChart(newChart);
    delete oldChart;
}

void ComparisonWidget::clearChart()
{
    QChart *oldChart = m_chartView->chart();

    auto *newChart = new QChart();
    newChart->setTitle(
        tr("Marque exatamente duas amostras e clique em Comparar para ver o gráfico"));
    StyleManager::applyChartTheme(newChart);

    m_chartView->setChart(newChart);
    delete oldChart;
}
