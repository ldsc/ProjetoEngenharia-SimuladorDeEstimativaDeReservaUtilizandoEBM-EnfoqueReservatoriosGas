#include "CorrelationRadarChartView.h"

#include "StyleManager.h"

#include <QCategoryAxis>
#include <QFontMetrics>
#include <QLegend>
#include <QLegendMarker>
#include <QLineSeries>
#include <QPolarChart>
#include <QValueAxis>

#include <algorithm>
#include <limits>

namespace {
// Largura de referencia (px) reservada por item de legenda - com varias
// series (base + candidatas, ate 6 nomes normais) disputando uma unica
// linha horizontal no rodape do grafico, o Qt Charts elide sozinho pra
// "..." fixo pra todo mundo, sem opcao de desligar (QLegend nao tem um
// "truncateLabels" como QAbstractAxis - so os eixos tem essa
// propriedade). Elidindo AQUI, antes de entregar o nome pro Qt Charts,
// com Qt::ElideMiddle, preserva prefixo E sufixo - importante nesta
// convencao de nome real ("B01-PIAC-0623" vs "T01-PIAC-0623" vs
// "B01-PIAC-0925": prefixo E sufixo diferenciam, elidir so o fim (o
// padrao do Qt) apaga justamente a parte que muda no meio/fim).
const int kLegendItemWidthPx = 190;
}

CorrelationRadarChartView::CorrelationRadarChartView(QWidget *parent)
    : QChartView(parent)
{
    clearChart();
}

void CorrelationRadarChartView::clearChart()
{
    QChart *oldChart = chart();

    auto *newChart = new QPolarChart();
    newChart->setTitle(tr("Selecione biomarcadores e clique em \"Buscar correlações\" para ver o radar"));
    StyleManager::applyChartTheme(newChart);

    setChart(newChart);
    delete oldChart;
}

QVector<QMap<int, double>> CorrelationRadarChartView::normalizePerAxis(
    const QVector<QString> &biomarkers, const QVector<Series> &series)
{
    QVector<QMap<int, double>> normalized(series.size());

    // Min-max POR EIXO - so entre as series que de fato tem aquele
    // biomarcador (uma serie sem ele nao participa da conta, nem entra
    // no resultado - ver cabecalho).
    for (int axis = 0; axis < biomarkers.size(); ++axis) {
        const QString &biomarker = biomarkers.at(axis);

        double minValue = std::numeric_limits<double>::max();
        double maxValue = std::numeric_limits<double>::lowest();
        int presentCount = 0;
        for (const Series &s : series) {
            const auto it = s.values.constFind(biomarker);
            if (it == s.values.constEnd())
                continue;
            minValue = std::min(minValue, it.value());
            maxValue = std::max(maxValue, it.value());
            ++presentCount;
        }
        if (presentCount == 0)
            continue;

        const double range = maxValue - minValue;
        for (int i = 0; i < series.size(); ++i) {
            const auto it = series.at(i).values.constFind(biomarker);
            if (it == series.at(i).values.constEnd())
                continue;
            // Sem variacao entre as series (um unico valor presente, ou
            // todos iguais) - 50% neutro, nem "no maximo" nem "no
            // minimo" ali (ver cabecalho).
            const double percent = (range > 0.0) ? ((it.value() - minValue) / range) * 100.0 : 50.0;
            normalized[i].insert(axis, percent);
        }
    }

    return normalized;
}

void CorrelationRadarChartView::setResults(const QVector<QString> &biomarkers, const QVector<Series> &series)
{
    if (biomarkers.isEmpty() || series.isEmpty()) {
        clearChart();
        return;
    }

    QChart *oldChart = chart();

    auto *newChart = new QPolarChart();
    newChart->legend()->setVisible(true);
    // Legenda VERTICAL (direita), nao horizontal embaixo - com ate 6
    // series (base + candidatas) disputando uma unica linha, cada nome
    // ganhava so ~115px de largura, pouco pra qualquer nome de amostra
    // real, mesmo depois de pre-elidir aqui (Qt Charts elide de novo em
    // cima do texto ja curto, sem opcao de desligar - confirmado
    // rodando o programa de verdade). Vertical da uma COLUNA inteira pra
    // cada nome em vez de uma fatia de linha dividida por 6.
    newChart->legend()->setAlignment(Qt::AlignRight);

    const int axisCount = biomarkers.size();
    const double angleStep = 360.0 / axisCount;

    // Rotulo do eixo i fica no valor (i+1)*angleStep (QCategoryAxis em
    // modo OnValue desenha o rotulo no FIM do intervalo da categoria) -
    // os pontos de dado do biomarcador i usam o mesmo angulo la embaixo,
    // pra cada eixo/rotulo bater exatamente com a raia onde os dados dele
    // sao plotados.
    auto *angularAxis = new QCategoryAxis();
    angularAxis->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    for (int i = 0; i < axisCount; ++i)
        angularAxis->append(biomarkers.at(i), (i + 1) * angleStep);
    angularAxis->setRange(0, 360);
    newChart->addAxis(angularAxis, QPolarChart::PolarOrientationAngular);

    auto *radialAxis = new QValueAxis();
    radialAxis->setRange(0, 100);
    radialAxis->setLabelFormat(QStringLiteral("%d%%"));
    radialAxis->setTitleText(tr("% do intervalo (mín-máx por eixo)"));
    newChart->addAxis(radialAxis, QPolarChart::PolarOrientationRadial);

    const QVector<QMap<int, double>> normalized = normalizePerAxis(biomarkers, series);

    for (int s = 0; s < series.size(); ++s) {
        const QMap<int, double> &points = normalized.at(s);
        const bool allAxesPresent = (points.size() == axisCount);

        // Biomarcador ausente nesta serie interrompe a linha naquele eixo
        // em vez de plotar 0% (que enganaria insinuando um valor real
        // baixo) - fragmenta em blocos contiguos de eixos presentes. So o
        // primeiro fragmento entra na legenda (nome da amostra); os
        // demais reusam a MESMA cor (lida de volta do primeiro depois de
        // anexado ao chart, que e quando o Qt Charts atribui a cor do
        // tema) com o marcador de legenda escondido, senao a legenda
        // repetiria o nome da amostra uma vez por fragmento.
        QColor seriesColor;
        bool firstFragment = true;
        int axis = 0;
        while (axis < axisCount) {
            if (!points.contains(axis)) {
                ++axis;
                continue;
            }
            int end = axis;
            while (end + 1 < axisCount && points.contains(end + 1))
                ++end;

            auto *line = new QLineSeries();
            line->setName(QFontMetrics(font()).elidedText(
                series.at(s).name, Qt::ElideMiddle, kLegendItemWidthPx));
            for (int i = axis; i <= end; ++i)
                line->append((i + 1) * angleStep, points.value(i));

            // Nenhum biomarcador excluido nesta serie - fecha o poligono
            // (repete o primeiro ponto no fim) em vez de deixar uma
            // lacuna visual entre o ultimo eixo e o primeiro, que so faz
            // sentido quando o circulo inteiro esta mesmo completo.
            if (allAxesPresent && axis == 0 && end == axisCount - 1)
                line->append(angleStep, points.value(0));

            newChart->addSeries(line);
            line->attachAxis(angularAxis);
            line->attachAxis(radialAxis);

            if (firstFragment) {
                seriesColor = line->color();
                firstFragment = false;
            } else {
                line->setColor(seriesColor);
                for (QLegendMarker *marker : newChart->legend()->markers(line))
                    marker->setVisible(false);
            }

            axis = end + 1;
        }
    }

    StyleManager::applyChartTheme(newChart);
    newChart->setAnimationOptions(QChart::SeriesAnimations);

    setChart(newChart);
    delete oldChart;
}
