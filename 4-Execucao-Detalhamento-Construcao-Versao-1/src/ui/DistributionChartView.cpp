#include "DistributionChartView.h"

#include "StyleManager.h"
#include "ThemeManager.h"

#include <QBarCategoryAxis>
#include <QHorizontalBarSeries>
#include <QBarSet>
#include <QChart>
#include <QLegend>
#include <QPainter>
#include <QPair>
#include <QValueAxis>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace {
// Mesma ordenacao (contagem decrescente) do texto equivalente
// (StatisticsWidget::formatDistribution) - so pra bater visualmente com a
// lista de texto que fica ao lado do grafico. "Outras" (soma do resto,
// DashboardWidget::topNWithOthers) vai sempre por ultimo, mesmo sendo a
// maior - senao aparecia no topo como se fosse uma bacia.
QVector<QPair<QString, int>> sortedByCountDesc(const QMap<QString, int> &distribution)
{
    QVector<QPair<QString, int>> entries;
    for (auto it = distribution.constBegin(); it != distribution.constEnd(); ++it)
        entries.append({it.key(), it.value()});
    const QStringList others = {QObject::tr("Outras"), QObject::tr("Outros")};
    std::stable_sort(entries.begin(), entries.end(), [&](const auto &a, const auto &b) {
        const bool aOthers = others.contains(a.first), bOthers = others.contains(b.first);
        if (aOthers != bOthers)
            return bOthers;
        return a.second > b.second;
    });
    return entries;
}

// Altura minima por categoria (linha) - qualquer distribuicao com muitas
// categorias (ex.: bacia/pais, 15+ valores) precisa de altura de verdade
// pra cada rotulo ficar legivel, nao so um valor fixo pequeno.
const int kRowHeight = 34;
const int kChartChrome = 70; // titulo + eixo X + margens
}

DistributionChartView::DistributionChartView(QWidget *parent)
    : QChartView(new QChart(), parent)
{
    setRenderHint(QPainter::Antialiasing);
    setMinimumHeight(220);
}

void DistributionChartView::setDistribution(const QString &seriesTitle, const QMap<QString, int> &distribution,
    const QString &axisTitle)
{
    // setChart() nao deleta o QChart anterior - ver DistributionChartView.h.
    QChart *oldChart = chart();

    auto *barSet = new QBarSet(seriesTitle);
    QStringList categories;
    int maxCount = 0;
    // Ordem crescente aqui (nao decrescente) - QHorizontalBarSeries +
    // QBarCategoryAxis desenha a primeira categoria anexada embaixo e
    // sobe a partir dela, entao pra maior contagem ficar no TOPO (leitura
    // mais natural, mesma ordem "maior primeiro" que a versao anterior em
    // barras verticais tinha da esquerda pra direita) precisa anexar do
    // menor pro maior.
    QVector<QPair<QString, int>> entries = sortedByCountDesc(distribution);
    if (m_sortByLabel) {
        // Rotulos numericos (anos) primeiro, em ordem; texto ("sem data") no fim.
        std::stable_sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) {
            bool aNum = false, bNum = false;
            const int av = a.first.toInt(&aNum), bv = b.first.toInt(&bNum);
            if (aNum != bNum)
                return aNum;
            return aNum ? av < bv : a.first < b.first;
        });
    }
    std::reverse(entries.begin(), entries.end());
    for (const auto &entry : entries) {
        *barSet << entry.second;
        categories << (entry.first.isEmpty() ? tr("(sem valor)") : entry.first);
        maxCount = std::max(maxCount, entry.second);
    }

    // Barras HORIZONTAIS, nao verticais - com muitas categorias (17+ em
    // "Distribuição por Bacia"/"por País") o espaco horizontal por
    // categoria de uma barra vertical fica pequeno demais pro nome
    // inteiro, e QBarCategoryAxis elide tudo pra "..." (bug real
    // confirmado rodando o programa de verdade com bastante tempo de
    // espera antes da captura - nao era so tela apressada, nem rotacionar
    // o rotulo resolveu, o elide do Qt Charts usa a largura horizontal da
    // categoria independente do angulo do texto). Horizontal usa a
    // ALTURA do grafico por categoria em vez da largura - funciona pra
    // qualquer quantidade de categorias, so cresce a altura do grafico
    // (ver setMinimumHeight abaixo).
    auto *series = new QHorizontalBarSeries();
    series->append(barSet);
    if (m_valueLabels) {
        series->setLabelsVisible(true);
        series->setLabelsPosition(QAbstractBarSeries::LabelsOutsideEnd);
        series->setLabelsFormat(QStringLiteral("@value"));
        barSet->setLabelColor(ThemeManager::textPrimary());
    }

    auto *newChart = new QChart();
    newChart->legend()->hide();
    // Vazio: so o aviso no titulo, sem eixo "0 0 0 1" sem significado.
    if (distribution.isEmpty()) {
        delete series;
        newChart->setTitle(tr("%1 - sem dados ainda").arg(seriesTitle));
        StyleManager::applyChartTheme(newChart);
        setChart(newChart);
        delete oldChart;
        setMinimumHeight(220);
        return;
    }
    newChart->addSeries(series);
    newChart->setTitle(seriesTitle);

    auto *axisY = new QBarCategoryAxis();
    axisY->append(categories);
    // truncateLabels(true) e' o padrao do Qt Charts - elide pra "..." se o
    // rotulo nao couber na area calculada automaticamente, mesmo com
    // altura de sobra por categoria (a causa raiz real do bug, nao so o
    // eixo errado - confirmado testando so a troca pra horizontal antes
    // disso, que ainda elidia). Sem isso, nomes de bacia mais longos
    // ("Southern Arabian Gulf", "Dezful Embayment") nunca aparecem inteiros.
    axisY->setTruncateLabels(false);
    newChart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    auto *axisX = new QValueAxis();
    axisX->setLabelFormat(QStringLiteral("%d"));
    axisX->setTitleText(axisTitle.isEmpty() ? tr("Amostras") : axisTitle);
    // Pelo menos 1 no topo - QValueAxis com min==max (distribuicao vazia)
    // fica com escala degenerada.
    // Folga de ~12% com rotulo de valor na ponta da barra, senao o numero
    // da maior barra sai cortado na borda do grafico.
    axisX->setRange(0, std::max(1, m_valueLabels ? static_cast<int>(std::ceil(maxCount * 1.12)) : maxCount));
    // Marcas redondas (0, 10, 20...) em vez de 0, 11, 23, 35, 47.
    axisX->applyNiceNumbers();
    newChart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    StyleManager::applyChartTheme(newChart);
    newChart->setAnimationOptions(QChart::SeriesAnimations);

    setChart(newChart);
    delete oldChart;

    // Cresce com o numero de categorias - senao muitas categorias ficam
    // com linhas espremidas mesmo com o eixo certo (ver kRowHeight acima).
    setMinimumHeight(std::max(220, static_cast<int>(categories.size()) * kRowHeight + kChartChrome));
}
