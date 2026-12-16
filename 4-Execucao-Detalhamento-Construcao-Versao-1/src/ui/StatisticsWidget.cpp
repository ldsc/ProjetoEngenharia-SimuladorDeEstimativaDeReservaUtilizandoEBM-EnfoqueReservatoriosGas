#include "StatisticsWidget.h"

#include "DistributionChartView.h"
#include "Oil.h"
#include "OilService.h"
#include "StatisticsData.h"
#include "StatisticsService.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
// Valor de uma estatistica (media, desvio...) no formato dos cartoes do
// Dashboard: numero grande, rotulo pequeno em cima.
QString statText(const StatisticsData &stats, double value)
{
    return stats.count == 0 ? QStringLiteral("-") : QLocale().toString(value, 'f', 1);
}
}

StatisticsWidget::StatisticsWidget(OilService *oilService, StatisticsService *statisticsService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_statisticsService(statisticsService)
    , m_countryChart(nullptr)
    , m_typeChart(nullptr)
    , m_statusChart(nullptr)
{
    setupUi();
    updateDisplay();
}

void StatisticsWidget::setupUi()
{
    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    outerLayout->setSpacing(ThemeManager::spacing());

    auto *toolbar = new QHBoxLayout();
    auto *title = new QLabel(tr("Estatísticas"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    // Sem botao "Atualizar" - ver racional em OilLibraryWidget::setupUi().

    toolbar->addWidget(title);
    toolbar->addStretch();
    outerLayout->addLayout(toolbar);

    // Os 3 graficos de distribuicao somam facil mais altura que a janela
    // padrao (1024x768, MainWindow::setupUi) - conteudo rolavel, mesmo
    // padrao de OilLibraryWidget/WelcomeDialog.
    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget(scrollArea);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(ThemeManager::spacing());

    // Cada secao vira um card com borda/sombra (mesmo estilo do Dashboard,
    // StyleManager::cardStyleSheet()/applyCardShadow() - antes essa aba
    // era so texto corrido sem nenhuma separacao visual entre secoes,
    // destoando do resto do programa - Planejamento.md).
    auto makeCard = [content, layout]() {
        auto *frame = new QFrame(content);
        frame->setStyleSheet(StyleManager::cardStyleSheet());
        StyleManager::applyCardShadow(frame);
        auto *cardLayout = new QVBoxLayout(frame);
        cardLayout->setContentsMargins(16, 14, 16, 14);
        cardLayout->setSpacing(6);
        layout->addWidget(frame);
        return cardLayout;
    };

    // border: none explicito nos labels abaixo - QLabel e subclasse de
    // QFrame no Qt, entao herdariam a borda do "QFrame { border: ...; }"
    // de StyleManager::cardStyleSheet() (aplicado em makeCard() acima)
    // sem isso, mesma causa raiz ja corrigida na tela de boas-vindas e
    // no Dashboard (Bloco 6, Planejamento.md).
    auto heading = [](const QString &text) {
        auto *label = new QLabel(text);
        label->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 600; border: none;"));
        return label;
    };

    // Grau API e profundidade: cinco numeros em destaque lado a lado
    // (antes, texto corrido "Media: ... Desvio: ..." em fonte pequena).
    auto *numbersRow = new QHBoxLayout();
    numbersRow->setSpacing(ThemeManager::spacing());
    layout->addLayout(numbersRow);
    auto addStatsCard = [&](const QString &title, QVector<QLabel *> &values) {
        auto *frame = new QFrame(content);
        frame->setStyleSheet(StyleManager::cardStyleSheet());
        StyleManager::applyCardShadow(frame);
        auto *cardLayout = new QVBoxLayout(frame);
        cardLayout->setContentsMargins(16, 14, 16, 14);
        cardLayout->addWidget(heading(title));
        auto *grid = new QGridLayout();
        grid->setHorizontalSpacing(24);
        const QStringList names = {tr("Média"), tr("Desvio padrão"), tr("Mínimo"), tr("Máximo"), tr("Amostras")};
        for (int i = 0; i < names.size(); ++i) {
            auto *name = new QLabel(names.at(i));
            name->setStyleSheet(QStringLiteral("color: %1; font-size: 13px; border: none;")
                                    .arg(ThemeManager::textSecondary().name()));
            auto *value = new QLabel(QStringLiteral("-"));
            value->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700; border: none;"));
            grid->addWidget(name, 0, i);
            grid->addWidget(value, 1, i);
            values << value;
        }
        cardLayout->addLayout(grid);
        numbersRow->addWidget(frame, 1);
    };
    addStatsCard(tr("Grau API"), m_apiValues);
    addStatsCard(tr("Profundidade (m)"), m_depthValues);

    // Distribuicoes: so o grafico, com o valor escrito em cada barra - a
    // lista em texto ao lado repetia os mesmos numeros.
    auto addNote = [&](DistributionChartView *chartView, QVBoxLayout *cardLayout) {
        auto *note = new QLabel(content);
        note->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(ThemeManager::textSecondary().name()));
        note->setVisible(false);
        cardLayout->addWidget(note);
        m_notes.insert(chartView, note);
    };
    auto addChartSection = [&](const QString &title) {
        QVBoxLayout *cardLayout = makeCard();
        cardLayout->addWidget(heading(title));
        auto *chartView = new DistributionChartView();
        chartView->setValueLabelsVisible(true);
        addNote(chartView, cardLayout);  // nota acima do grafico: o de paises e' longo
        cardLayout->addWidget(chartView);
        return chartView;
    };
    m_countryChart = addChartSection(tr("Amostras por País"));
    auto *smallRow = new QHBoxLayout();
    smallRow->setSpacing(ThemeManager::spacing());
    layout->addLayout(smallRow);
    auto addSmallChart = [&](const QString &title) {
        auto *frame = new QFrame(content);
        frame->setStyleSheet(StyleManager::cardStyleSheet());
        StyleManager::applyCardShadow(frame);
        auto *cardLayout = new QVBoxLayout(frame);
        cardLayout->setContentsMargins(16, 14, 16, 14);
        cardLayout->addWidget(heading(title));
        auto *chartView = new DistributionChartView();
        chartView->setValueLabelsVisible(true);
        addNote(chartView, cardLayout);  // nota acima do grafico: o de paises e' longo
        cardLayout->addWidget(chartView);
        smallRow->addWidget(frame, 1);
        return chartView;
    };
    m_typeChart = addSmallChart(tr("Amostras por Tipo"));
    m_statusChart = addSmallChart(tr("Amostras por Status"));

    layout->addStretch();

    scrollArea->setWidget(content);
    outerLayout->addWidget(scrollArea, 1);
}

void StatisticsWidget::updateDisplay()
{
    const QVector<std::shared_ptr<Oil>> oils = m_oilService->getAllOils();

    auto fill = [](const QVector<QLabel *> &labels, const StatisticsData &stats) {
        labels.at(0)->setText(statText(stats, stats.mean));
        labels.at(1)->setText(statText(stats, stats.stdDev));
        labels.at(2)->setText(statText(stats, stats.min));
        labels.at(3)->setText(statText(stats, stats.max));
        labels.at(4)->setText(QString::number(stats.count));
    };
    fill(m_apiValues, m_statisticsService->calculateAPIGravityStats(oils));
    fill(m_depthValues, m_statisticsService->calculateDepthStats(oils));

    const QMap<QString, int> countryDistribution = m_statisticsService->getCountryDistribution(oils);
    const QMap<QString, int> typeDistribution = m_statisticsService->getTypeDistribution(oils);
    const QMap<QString, int> statusDistribution = m_statisticsService->getStatusDistribution(oils);

    // Amostras sem valor (maioria das do laboratorio) saem do grafico - uma
    // barra "(sem valor)" achata as demais; a contagem vai numa nota.
    auto show = [this, &oils](DistributionChartView *chart, const QString &title, QMap<QString, int> distribution) {
        const int missing = distribution.take(QString());
        chart->setDistribution(title, distribution);
        QLabel *note = m_notes.value(chart);
        note->setText(tr("%1 de %2 amostras sem informação (fora do gráfico).").arg(missing).arg(oils.size()));
        note->setVisible(missing > 0);
    };
    show(m_countryChart, tr("País"), countryDistribution);
    show(m_typeChart, tr("Tipo"), typeDistribution);
    show(m_statusChart, tr("Status"), statusDistribution);
}

void StatisticsWidget::refresh()
{
    updateDisplay();
}
