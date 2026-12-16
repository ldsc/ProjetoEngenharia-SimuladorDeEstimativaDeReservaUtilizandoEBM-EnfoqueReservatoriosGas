#include "ComparisonWidget.h"

#include "ComparisonResult.h"
#include "ComparisonService.h"
#include "ListSearchFilter.h"
#include "Oil.h"
#include "OilService.h"
#include "ThemeManager.h"

#include <QAbstractItemView>
#include <QChartView>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ComparisonWidget::ComparisonWidget(OilService *oilService, ComparisonService *comparisonService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_comparisonService(comparisonService)
    , m_oilsList(nullptr)
    , m_selectAllButton(nullptr)
    , m_clearSelectionButton(nullptr)
    , m_resultLabel(nullptr)
    , m_comparisonTable(nullptr)
    , m_chartView(nullptr)
{
    setupUi();
    populateOilsList();
}

void ComparisonWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    layout->setSpacing(ThemeManager::spacing());

    auto *title = new QLabel(tr("Comparar Amostras"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    layout->addWidget(title);

    auto *introLabel = new QLabel(
        tr("Marque duas ou mais amostras e clique em Comparar pra ver uma tabela lado a "
           "lado. Com exatamente duas marcadas, o índice de similaridade e o gráfico de "
           "barras também aparecem."),
        this);
    introLabel->setWordWrap(true);
    layout->addWidget(introLabel);

    // Mesmo padrao de MultivariateAnalysisWidget::m_oilsList (lista com
    // checkbox + Selecionar todos/Limpar selecao) - sem conexao a
    // itemChanged aqui, diferente de la, porque nada precisa recalcular
    // ao vivo a cada marcacao (so no clique de "Comparar").
    auto *selectionRow = new QHBoxLayout();
    selectionRow->setSpacing(ThemeManager::spacingMD());

    // Busca e botoes numa linha so, acima da lista, com "Comparar" junto
    // (antes ficava sozinho no canto direito, longe da lista, e os dois
    // botoes de selecao ocupavam a largura inteira).
    auto *oilsColumn = new QVBoxLayout();
    m_oilsList = new QListWidget(this);
    m_oilsList->setObjectName(QStringLiteral("comparisonOilsList"));
    m_oilsList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_oilsList->setMaximumHeight(220);

    auto *oilsButtonsRow = new QHBoxLayout();
    oilsButtonsRow->addWidget(new QLabel(tr("Amostras:"), this));
    oilsButtonsRow->addWidget(ListSearchFilter::create(m_oilsList, this), 1);
    m_selectAllButton = new QPushButton(tr("Selecionar todos"), this);
    m_selectAllButton->setToolTip(tr("Marca as amostras visíveis (respeita a busca)."));
    m_clearSelectionButton = new QPushButton(tr("Limpar seleção"), this);
    connect(m_selectAllButton, &QPushButton::clicked, this, &ComparisonWidget::onSelectAllOils);
    connect(m_clearSelectionButton, &QPushButton::clicked, this, &ComparisonWidget::onClearOilsSelection);
    oilsButtonsRow->addWidget(m_selectAllButton);
    oilsButtonsRow->addWidget(m_clearSelectionButton);
    auto *compareButton = new QPushButton(tr("Comparar"), this);
    compareButton->setObjectName(QStringLiteral("compareButton"));
    connect(compareButton, &QPushButton::clicked, this, &ComparisonWidget::onCompareClicked);
    oilsButtonsRow->addSpacing(ThemeManager::spacingMD());
    oilsButtonsRow->addWidget(compareButton);
    oilsColumn->addLayout(oilsButtonsRow);
    oilsColumn->addWidget(m_oilsList);
    selectionRow->addLayout(oilsColumn, 1);
    layout->addLayout(selectionRow);

    m_resultLabel = new QLabel(tr("Selecione ao menos duas amostras e clique em Comparar."), this);
    m_resultLabel->setObjectName(QStringLiteral("comparisonResultLabel"));
    m_resultLabel->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 600;"));
    layout->addWidget(m_resultLabel);

    // Tabela lado a lado (amostras em coluna, 1 propriedade por linha) -
    // ver ComparisonWidgetTable.cpp. Cresce em largura com o numero de
    // amostras marcadas (rolagem horizontal propria do QTableWidget, sem
    // precisar de QScrollArea externo).
    m_comparisonTable = new QTableWidget(this);
    m_comparisonTable->setObjectName(QStringLiteral("comparisonTable"));
    m_comparisonTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_comparisonTable, 1);

    // Grafico so aparece com exatamente 2 amostras marcadas (ver
    // ComparisonWidget.h pro racional) - ComparisonWidgetChart.cpp,
    // inalterado desde a Fase 9.
    m_chartView = new QChartView(this);
    m_chartView->setMinimumHeight(280);
    layout->addWidget(m_chartView);
    clearChart();
}

void ComparisonWidget::refresh()
{
    populateOilsList();

    // Mesmo racional de MultivariateAnalysisWidget::refresh() - qualquer
    // tabela/grafico calculado era em cima do banco antigo, nao faz mais
    // sentido depois da troca.
    m_resultLabel->setText(tr("Selecione ao menos duas amostras e clique em Comparar."));
    clearComparisonTable();
    clearChart();
}

void ComparisonWidget::onCompareClicked()
{
    const QVector<int> ids = checkedOilIds();
    if (ids.size() < 2) {
        m_resultLabel->setText(tr("Selecione ao menos duas amostras e clique em Comparar."));
        clearComparisonTable();
        clearChart();
        return;
    }

    QVector<std::shared_ptr<Oil>> oils;
    oils.reserve(ids.size());
    for (int id : ids) {
        if (auto oil = m_oilService->getOilById(id))
            oils.append(oil);
    }
    if (oils.size() < 2) {
        m_resultLabel->setText(tr("Não foi possível carregar as amostras selecionadas."));
        clearComparisonTable();
        clearChart();
        return;
    }

    buildComparisonTable(oils);

    if (oils.size() == 2) {
        const ComparisonResult result = m_comparisonService->compareOils(*oils.at(0), *oils.at(1));
        m_resultLabel->setText(result.sufficient
            ? tr("Similaridade de cadastro: %1% — %2 (critérios usados: %3; não usa biomarcadores)")
                  .arg(result.similarity * 100.0, 0, 'f', 1)
                  .arg(result.classification)
                  .arg(result.criteria)
            : tr("Similaridade de cadastro não calculada: dados insuficientes (critérios disponíveis: %1).")
                  .arg(result.criteria));
        m_resultLabel->setWordWrap(true);
        updateChart(*oils.at(0), *oils.at(1));
    } else {
        m_resultLabel->setText(tr("%1 amostras comparadas.").arg(oils.size()));
        clearChart();
    }
}
