#include "MultivariateAnalysisWidget.h"

#include "MultivariateMatrixBuilder.h"

#include "DendrogramView.h"
#include "ListSearchFilter.h"
#include "PcaScatterChartView.h"
#include "PcaService.h"
#include "ThemeManager.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

MultivariateAnalysisWidget::MultivariateAnalysisWidget(OilService *oilService, PcaService *pcaService,
    HierarchicalClusterService *clusterService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_pcaService(pcaService)
    , m_clusterService(clusterService)
    , m_oilsList(nullptr)
    , m_selectAllOilsButton(nullptr)
    , m_clearOilsButton(nullptr)
    , m_ratiosList(nullptr)
    , m_subTabs(nullptr)
    , m_calculateButton(nullptr)
    , m_pcaStatusLabel(nullptr)
    , m_varianceLabel(nullptr)
    , m_chartView(nullptr)
    , m_linkageCombo(nullptr)
    , m_kSpin(nullptr)
    , m_generateDendrogramButton(nullptr)
    , m_dendrogramStatusLabel(nullptr)
    , m_dendrogramView(nullptr)
{
    setupUi();
    populateOilsList();
    refreshRatiosList();
}

void MultivariateAnalysisWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingLG(), ThemeManager::spacingLG(),
        ThemeManager::spacingLG(), ThemeManager::spacingLG());
    layout->setSpacing(ThemeManager::spacing());

    auto *introLabel = new QLabel(
        tr("Selecione as amostras a comparar; a lista de razões abaixo mostra só as que "
           "TODAS as amostras marcadas têm em comum, e atualiza sozinha conforme você "
           "muda a seleção. A seleção é compartilhada entre PCA e Dendrograma."),
        this);
    introLabel->setWordWrap(true);
    layout->addWidget(introLabel);

    auto *selectionRow = new QHBoxLayout();
    selectionRow->setSpacing(ThemeManager::spacingMD());

    auto *oilsColumn = new QVBoxLayout();
    m_oilsList = new QListWidget(this);
    m_oilsList->setObjectName(QStringLiteral("multivariateOilsList"));
    m_oilsList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_oilsList, &QListWidget::itemChanged, this, &MultivariateAnalysisWidget::onOilsSelectionChanged);

    // Busca e botoes compactos acima da lista (mesmo arranjo de Comparar).
    auto *oilsButtonsRow = new QHBoxLayout();
    oilsButtonsRow->addWidget(new QLabel(tr("Amostras:"), this));
    oilsButtonsRow->addWidget(ListSearchFilter::create(m_oilsList, this), 1);
    m_selectAllOilsButton = new QPushButton(tr("Selecionar todos"), this);
    m_selectAllOilsButton->setToolTip(tr("Marca as amostras visíveis (respeita a busca)."));
    m_clearOilsButton = new QPushButton(tr("Limpar seleção"), this);
    connect(m_selectAllOilsButton, &QPushButton::clicked, this, &MultivariateAnalysisWidget::onSelectAllOils);
    connect(m_clearOilsButton, &QPushButton::clicked, this, &MultivariateAnalysisWidget::onClearOilsSelection);
    oilsButtonsRow->addWidget(m_selectAllOilsButton);
    oilsButtonsRow->addWidget(m_clearOilsButton);
    oilsColumn->addLayout(oilsButtonsRow);
    oilsColumn->addWidget(m_oilsList, 1);
    selectionRow->addLayout(oilsColumn, 1);

    auto *ratiosColumn = new QVBoxLayout();
    ratiosColumn->addWidget(new QLabel(tr("Razões em comum:"), this));
    m_ratiosList = new QListWidget(this);
    m_ratiosList->setObjectName(QStringLiteral("multivariateRatiosList"));
    m_ratiosList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ratiosColumn->addWidget(m_ratiosList, 1);
    // Imputacao pela media (MultivariateMatrixBuilder::imputeMissing) - o
    // padrao do artigo; desligada, volta a interseccao estrita.
    m_imputeCheck = new QCheckBox(tr("Preencher valores ausentes com a média da coluna (razões em ≥ 70% das amostras, como no artigo)"), this);
    m_imputeCheck->setChecked(MultivariateMatrixBuilder::imputeMissing());
    connect(m_imputeCheck, &QCheckBox::toggled, this, [this](bool on) {
        MultivariateMatrixBuilder::setImputeMissing(on);
        onOilsSelectionChanged();
    });
    ratiosColumn->addWidget(m_imputeCheck);
    selectionRow->addLayout(ratiosColumn, 1);

    layout->addLayout(selectionRow);

    m_subTabs = new QTabWidget(this);
    m_subTabs->setObjectName(QStringLiteral("multivariateSubTabs"));
    m_subTabs->addTab(setupPcaTab(), tr("PCA"));
    m_subTabs->addTab(setupDendrogramTab(), tr("Dendrograma"));
    layout->addWidget(m_subTabs, 2);
}

QWidget *MultivariateAnalysisWidget::setupPcaTab()
{
    auto *tab = new QWidget(this);
    auto *layout = new QVBoxLayout(tab);

    auto *calculateRow = new QHBoxLayout();
    calculateRow->addStretch();
    m_calculateButton = new QPushButton(tr("Calcular PCA"), tab);
    m_calculateButton->setObjectName(QStringLiteral("calculatePcaButton"));
    connect(m_calculateButton, &QPushButton::clicked, this, &MultivariateAnalysisWidget::onCalculatePca);
    calculateRow->addWidget(m_calculateButton);
    layout->addLayout(calculateRow);

    m_pcaStatusLabel = new QLabel(tab);
    m_pcaStatusLabel->setWordWrap(true);
    layout->addWidget(m_pcaStatusLabel);

    m_varianceLabel = new QLabel(tab);
    layout->addWidget(m_varianceLabel);

    m_chartView = new PcaScatterChartView(tab);
    layout->addWidget(m_chartView, 1);

    return tab;
}

QWidget *MultivariateAnalysisWidget::setupDendrogramTab()
{
    auto *tab = new QWidget(this);
    auto *layout = new QVBoxLayout(tab);

    auto *controlsRow = new QHBoxLayout();
    controlsRow->addWidget(new QLabel(tr("Método de ligação:"), tab));
    m_linkageCombo = new QComboBox(tab);
    m_linkageCombo->setObjectName(QStringLiteral("linkageMethodCombo"));
    // Ward.D2 primeiro (pre-selecionado) - unico validado contra o
    // gabarito do laboratorio (Planejamento.md, Fase 10); os outros tres
    // ficam disponiveis mas sem essa indicacao (ver racional completo em
    // HierarchicalClusterService.h).
    m_linkageCombo->addItem(tr("Ward.D2 ✓ validado contra análise do laboratório"),
        static_cast<int>(HierarchicalClusterService::LinkageMethod::WardD2));
    m_linkageCombo->addItem(tr("Média"), static_cast<int>(HierarchicalClusterService::LinkageMethod::Average));
    m_linkageCombo->addItem(tr("Completa"), static_cast<int>(HierarchicalClusterService::LinkageMethod::Complete));
    m_linkageCombo->addItem(tr("Simples"), static_cast<int>(HierarchicalClusterService::LinkageMethod::Single));
    controlsRow->addWidget(m_linkageCombo, 1);

    controlsRow->addWidget(new QLabel(tr("K (clusters):"), tab));
    m_kSpin = new QSpinBox(tab);
    m_kSpin->setObjectName(QStringLiteral("clusterKSpin"));
    m_kSpin->setRange(2, 20);
    m_kSpin->setValue(3);
    controlsRow->addWidget(m_kSpin);

    m_generateDendrogramButton = new QPushButton(tr("Gerar Dendrograma"), tab);
    m_generateDendrogramButton->setObjectName(QStringLiteral("generateDendrogramButton"));
    connect(m_generateDendrogramButton, &QPushButton::clicked,
        this, &MultivariateAnalysisWidget::onGenerateDendrogram);
    controlsRow->addWidget(m_generateDendrogramButton);
    layout->addLayout(controlsRow);

    m_dendrogramStatusLabel = new QLabel(tab);
    m_dendrogramStatusLabel->setWordWrap(true);
    layout->addWidget(m_dendrogramStatusLabel);

    // QScrollArea com scroll horizontal - DendrogramView::sizeHint()
    // cresce com o numero de amostras (largura fixa por folha), pra
    // nomes completos nunca ficarem espremidos/cortados com muitas
    // amostras selecionadas (mesmo cuidado da "coluna cortada" do
    // CorrelationDialog, Planejamento.md).
    auto *scrollArea = new QScrollArea(tab);
    scrollArea->setWidgetResizable(false);
    m_dendrogramView = new DendrogramView(scrollArea);
    scrollArea->setWidget(m_dendrogramView);
    layout->addWidget(scrollArea, 1);

    return tab;
}
