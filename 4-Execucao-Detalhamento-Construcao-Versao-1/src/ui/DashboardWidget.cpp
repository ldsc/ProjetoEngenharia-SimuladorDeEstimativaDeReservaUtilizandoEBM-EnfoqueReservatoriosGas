#include "DashboardWidget.h"

#include "DistributionChartView.h"
#include "Oil.h"
#include "OilService.h"
#include "PieChartView.h"
#include "StatisticsService.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPair>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>

// Um "resumo rapido" (proposito do Dashboard, ver DashboardWidget.h) nao
// cabe 17 categorias distintas (caso real: Distribuicao por Bacia com o
// banco atual) - mesmo com o grafico crescendo pra caber, a maioria vira
// barras de contagem 1 pouco uteis de bater o olho. Colapsa pras N mais
// frequentes + "Outras" (soma do resto) - o detalhe completo continua
// disponivel na aba Estatisticas (pagina dedicada, com scroll).
// Tambem usado para operadores (DashboardWidgetLab.cpp) - a colecao
// inteira do LabGeo tem 38, e a legenda da pizza esticava a janela.
QMap<QString, int> DashboardWidget::topNWithOthers(const QMap<QString, int> &distribution, int n,
    const QString &othersLabel)
{
    if (distribution.size() <= n)
        return distribution;

    QVector<QPair<QString, int>> entries;
    for (auto it = distribution.constBegin(); it != distribution.constEnd(); ++it)
        entries.append({it.key(), it.value()});
    std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) {
        return a.second > b.second;
    });

    QMap<QString, int> result;
    int othersSum = 0;
    for (int i = 0; i < entries.size(); ++i) {
        if (i < n)
            result.insert(entries.at(i).first, entries.at(i).second);
        else
            othersSum += entries.at(i).second;
    }
    if (othersSum > 0)
        result.insert(othersLabel.isEmpty() ? tr("Outras") : othersLabel, othersSum);
    return result;
}

DashboardWidget::DashboardWidget(OilService *oilService, StatisticsService *statisticsService,
    ProfileIntegrationService *integrationService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_statisticsService(statisticsService)
    , m_totalOilsValue(nullptr)
    , m_statusValue(nullptr)
    , m_basinsValue(nullptr)
    , m_formationsValue(nullptr)
    , m_basinChart(nullptr)
    , m_typeChart(nullptr)
    , m_integrationService(integrationService)
{
    setupUi();
    updateDisplay();
}

void DashboardWidget::setupUi()
{
    // Conteudo rolavel: com a colecao inteira do laboratorio (dezenas de
    // anos de analise, alertas) a altura minima dos graficos passava da
    // tela e esticava a janela principal para fora dela.
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    scroll->setWidget(content);
    outer->addWidget(scroll);

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    layout->setSpacing(ThemeManager::spacing());

    auto *toolbar = new QHBoxLayout();
    auto *title = new QLabel(tr("Dashboard"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    // Sem botao "Atualizar" - ver racional em OilLibraryWidget::setupUi().
    toolbar->addWidget(title);
    toolbar->addStretch();
    layout->addLayout(toolbar);

    auto *cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(ThemeManager::spacing());
    m_totalOilsValue = addSummaryCard(cardsRow, tr("Total de Óleos"));
    m_statusValue = addSummaryCard(cardsRow, tr("Frescos / Biodegradados"));
    m_basinsValue = addSummaryCard(cardsRow, tr("Bacias Catalogadas"));
    m_formationsValue = addSummaryCard(cardsRow, tr("Formações Identificadas"));
    layout->addLayout(cardsRow);

    auto *chartsRow = new QHBoxLayout();
    chartsRow->setSpacing(ThemeManager::spacing());

    auto *basinColumn = new QVBoxLayout();
    auto *basinHeading = new QLabel(tr("Distribuição por Bacia"), this);
    basinHeading->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));
    basinColumn->addWidget(basinHeading);
    // Amostras sem bacia informada (maioria das do laboratorio) nao entram no
    // grafico - uma barra "(sem valor)" achatava as demais; a contagem fica
    // nesta nota.
    m_basinNote = new QLabel(this);
    m_basinNote->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(ThemeManager::textSecondary().name()));
    basinColumn->addWidget(m_basinNote);
    m_basinChart = new DistributionChartView(this);
    basinColumn->addWidget(m_basinChart);
    chartsRow->addLayout(basinColumn, 1);

    auto *typeColumn = new QVBoxLayout();
    auto *typeHeading = new QLabel(tr("Distribuição por Tipo"), this);
    typeHeading->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));
    typeColumn->addWidget(typeHeading);
    m_typeChart = new PieChartView(this);
    typeColumn->addWidget(m_typeChart);
    chartsRow->addLayout(typeColumn, 1);

    layout->addLayout(chartsRow, 1);
    setupLabSection(layout);
}

QLabel *DashboardWidget::addSummaryCard(QHBoxLayout *row, const QString &title)
{
    auto *frame = new QFrame(this);
    frame->setStyleSheet(StyleManager::cardStyleSheet());
    StyleManager::applyCardShadow(frame);

    auto *cardLayout = new QVBoxLayout(frame);
    cardLayout->setContentsMargins(16, 14, 16, 14);
    cardLayout->setSpacing(4);

    // border: none explicito nos dois labels abaixo - QLabel e subclasse
    // de QFrame no Qt, entao herdariam a borda do QFrame { border: ...; }
    // de StyleManager::cardStyleSheet() (aplicado em "frame" acima) sem
    // isso, mesma causa raiz ja corrigida na tela de boas-vindas (Bloco
    // 6, Planejamento.md).
    auto *titleLabel = new QLabel(title, frame);
    titleLabel->setWordWrap(true);
    titleLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 13px; border: none;")
        .arg(ThemeManager::textSecondary().name()));
    cardLayout->addWidget(titleLabel);

    auto *valueLabel = new QLabel(QStringLiteral("-"), frame);
    valueLabel->setStyleSheet(QStringLiteral("font-size: 26px; font-weight: 700; border: none;"));
    cardLayout->addWidget(valueLabel);

    row->addWidget(frame, 1);
    return valueLabel;
}

void DashboardWidget::refresh()
{
    updateDisplay();
}

void DashboardWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
}

void DashboardWidget::updateDisplay()
{
    const QVector<std::shared_ptr<Oil>> oils = m_oilService->getAllOils();

    m_totalOilsValue->setText(QString::number(oils.size()));

    const QMap<QString, int> statusDistribution = m_statisticsService->getStatusDistribution(oils);
    const int freshCount = statusDistribution.value(QStringLiteral("Fresco"), 0);
    const int biodegradedCount = statusDistribution.value(QStringLiteral("Biodegradado"), 0);
    m_statusValue->setText(tr("%1 / %2").arg(freshCount).arg(biodegradedCount));

    m_basinsValue->setText(QString::number(m_oilService->getAvailableBasins().size()));
    m_formationsValue->setText(QString::number(m_oilService->getAvailableFormations().size()));

    QMap<QString, int> basins = m_statisticsService->getBasinDistribution(oils);
    const int withoutBasin = basins.take(QString());
    m_basinNote->setText(withoutBasin > 0
            ? tr("Bacia não informada em %1 de %2 amostras (fora do gráfico).").arg(withoutBasin).arg(oils.size())
            : QString());
    m_basinNote->setVisible(withoutBasin > 0);
    m_basinChart->setDistribution(tr("Bacia"), topNWithOthers(basins, 8));
    m_typeChart->setDistribution(tr("Tipo"), m_statisticsService->getTypeDistribution(oils),
        &ThemeManager::colorForOilType);
    updateLabSection(oils);
}
