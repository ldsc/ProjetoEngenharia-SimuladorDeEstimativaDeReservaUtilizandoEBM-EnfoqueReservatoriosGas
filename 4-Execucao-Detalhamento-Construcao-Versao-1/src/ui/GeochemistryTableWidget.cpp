#include "GeochemistryTableWidget.h"

#include "CompoundMeasurement.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilService.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
QString optionalToText(const std::optional<double> &value)
{
    return value ? QString::number(*value, 'g', 7) : QString();
}
}

GeochemistryTableWidget::GeochemistryTableWidget(OilService *oilService, GeochemistryService *geochemistryService,
    CorrelationService *correlationService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_geochemistryService(geochemistryService)
    , m_correlationService(correlationService)
    , m_oilCombo(nullptr)
    , m_sourceCombo(nullptr)
    , m_categoryEdit(nullptr)
    , m_table(nullptr)
    , m_statusLabel(nullptr)
    , m_suggestedRatiosCombo(nullptr)
    , m_formulaEdit(nullptr)
    , m_ratioResultLabel(nullptr)
    , m_ratioTable(nullptr)
{
    setupUi();
    populateOilCombo();
}

void GeochemistryTableWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    layout->setSpacing(ThemeManager::spacing());

    // Uma linha so (padrao de barra de comandos de software de engenharia):
    // amostra, origem/categoria da leva colada e as acoes da amostra.
    auto *topBar = new QHBoxLayout();
    m_oilCombo = new QComboBox(this);
    m_oilCombo->setMinimumWidth(320);
    connect(m_oilCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, &GeochemistryTableWidget::onOilSelected);
    topBar->addWidget(new QLabel(tr("Amostra:"), this));
    topBar->addWidget(m_oilCombo, 1);

    // Origem/categoria valem pra leva inteira colada/salva - sem controle
    // por linha (escopo minimo, Planejamento.md).
    m_sourceCombo = new QComboBox(this);
    // DE PROPOSITO fora do tr() (Fase 11, Planejamento.md - auditoria de
    // strings sem tr()): m_sourceCombo->currentText() e gravado direto em
    // CompoundMeasurement::source (GeochemistryTableWidgetSave.cpp) - dado
    // persistido no banco, nao texto de tela. Traduzir mudaria o que fica
    // salvo (e destoaria de registros ja gravados como "FID"/"MS" antes da
    // traducao existir) - mesma classe de risco que Oil::type()/status().
    // "FID"/"MS" tambem sao siglas tecnicas ja em ingles mesmo na UI em
    // portugues (Flame Ionization Detector/Mass Spectrometry) - nao ha
    // ganho real em traduzir.
    m_sourceCombo->addItem(QStringLiteral("FID"));
    m_sourceCombo->addItem(QStringLiteral("MS"));
    m_categoryEdit = new QLineEdit(this);
    m_categoryEdit->setPlaceholderText(tr("ex.: Terpanos, Esteranos"));
    m_categoryEdit->setMaximumWidth(220);
    topBar->addWidget(new QLabel(tr("Origem:"), this));
    topBar->addWidget(m_sourceCombo);
    topBar->addWidget(new QLabel(tr("Categoria:"), this));
    topBar->addWidget(m_categoryEdit);
    topBar->addSpacing(ThemeManager::spacing());
    auto *saveButton = new QPushButton(tr("Salvar"), this);
    connect(saveButton, &QPushButton::clicked, this, &GeochemistryTableWidget::onSaveClicked);
    topBar->addWidget(saveButton);
    auto *fidButton = new QPushButton(tr("Anexar imagem FID..."), this);
    auto *msButton = new QPushButton(tr("Anexar imagem MS..."), this);
    connect(fidButton, &QPushButton::clicked, this, &GeochemistryTableWidget::onAttachFidImage);
    connect(msButton, &QPushButton::clicked, this, &GeochemistryTableWidget::onAttachMsImage);
    topBar->addWidget(fidButton);
    topBar->addWidget(msButton);
    setupCorrelationSection(topBar);
    layout->addLayout(topBar);

    // Duas zonas lado a lado: picos/compostos a esquerda, razoes (editor de
    // formula) a direita.
    auto *split = new QSplitter(Qt::Horizontal, this);
    split->setChildrenCollapsible(false);
    auto *left = new QWidget(split);
    auto *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    auto *leftTitle = new QLabel(tr("Picos e compostos"), left);
    leftTitle->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));
    leftLayout->addWidget(leftTitle);

    m_table = new QTableWidget(left);
    m_table->setColumnCount(ColumnCount);
    // Cabecalhos em portugues; o nome da coluna no relatorio do ChemStation
    // (de onde a tabela costuma ser colada) fica na dica de cada cabecalho.
    m_table->setHorizontalHeaderLabels({
        tr("Composto"), tr("T. retenção (min)"), tr("Área"), tr("Nº do pico"),
        tr("Largura (min)"), tr("Início (min)"), tr("Fim (min)"), tr("Família"), tr("Origem"),
    });
    const QStringList chemStationNames = {QString(), QStringLiteral("Ret Time"), QStringLiteral("Area"),
        QStringLiteral("Peak #"), QStringLiteral("Width"), QStringLiteral("Start Time"), QStringLiteral("End Time")};
    for (int column = 1; column < chemStationNames.size(); ++column)
        m_table->horizontalHeaderItem(column)->setToolTip(tr("No ChemStation: \"%1\"").arg(chemStationNames.at(column)));
    // Numeros e familia no tamanho do conteudo; so o nome do composto
    // estica - com largura igual para todas, cabecalho, area e familia
    // saiam cortados ("o de retencao", "43516.4899...", "Esteranos ...").
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(ColumnCompound, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    // Grade completa (linhas + colunas) trocada por listras alternadas -
    // grade de celula individual em tabela de varias colunas/linhas ficava
    // pesada visualmente (Planejamento.md, Bloco 5). setAlternatingRowColors
    // depende do QSS QTableWidget { alternate-background-color } acima em
    // StyleManager::styleSheet() pra ter uma cor visivel.
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    // Ctrl+V so funciona com o filtro instalado abaixo - QTableWidget nao
    // tem colagem em bloco nativa (ver pasteBlock()).
    m_table->installEventFilter(this);
    leftLayout->addWidget(m_table, 1);

    m_statusLabel = new QLabel(left);
    m_statusLabel->setWordWrap(true);
    leftLayout->addWidget(m_statusLabel);

    // Tabela vazia nao dizia o que fazer - dica aparece so sem compostos
    // (reloadCompounds).
    m_emptyHint = new QLabel(tr("Nenhum composto desta amostra ainda. Importe os cromatogramas (Biblioteca > "
                                "Importar cromatogramas) ou cole aqui a tabela de picos do ChemStation (Ctrl+V)."),
        left);
    m_emptyHint->setWordWrap(true);
    m_emptyHint->setStyleSheet(QStringLiteral("color: %1;").arg(ThemeManager::textSecondary().name()));
    leftLayout->insertWidget(leftLayout->indexOf(m_table), m_emptyHint);

    auto *right = new QWidget(split);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    setupRatioSection(rightLayout);

    split->addWidget(left);
    split->addWidget(right);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);
    split->setSizes({1000, 700});
    layout->addWidget(split, 1);
}

void GeochemistryTableWidget::refresh()
{
    populateOilCombo();
}

void GeochemistryTableWidget::populateOilCombo()
{
    m_oilCombo->clear();
    for (const auto &oil : m_oilService->getAllOils())
        m_oilCombo->addItem(oil->displayName(), oil->id());
    // Adicionar o 1o item ja dispara onOilSelected() via currentIndexChanged
    // (mesmo padrao de ClassificationWidget).
}

void GeochemistryTableWidget::onOilSelected()
{
    m_statusLabel->clear();
    reloadCompounds();
    reloadRatios();
    populateCompoundList();
    updateFormulaPreview();
}

void GeochemistryTableWidget::reloadCompounds()
{
    m_table->setRowCount(0);

    const int oilId = currentOilId();
    m_emptyHint->setVisible(oilId >= 0);
    if (oilId < 0)
        return;

    const QVector<CompoundMeasurement> compounds = m_geochemistryService->getCompounds(oilId);
    m_emptyHint->setVisible(compounds.isEmpty());
    m_table->setRowCount(compounds.size());
    for (int row = 0; row < compounds.size(); ++row)
        setRowFromMeasurement(row, compounds.at(row));
}

void GeochemistryTableWidget::setRowFromMeasurement(int row, const CompoundMeasurement &measurement)
{
    // O id persistido fica no UserRole da celula Composto - e o que
    // onSaveClicked() usa pra nao reenviar (duplicar) uma linha que ja
    // veio do banco (GeochemistryRepository ainda nao tem updateCompound,
    // so INSERT).
    auto *nameItem = new QTableWidgetItem(measurement.compoundName);
    nameItem->setData(Qt::UserRole, measurement.id);
    m_table->setItem(row, ColumnCompound, nameItem);

    m_table->setItem(row, ColumnRetentionTime, new QTableWidgetItem(optionalToText(measurement.retentionTime)));
    // Area 0 vinda da importacao automatica = "n.d." (abaixo do limite de
    // quantificacao, convencao do artigo).
    auto *areaItem = new QTableWidgetItem(measurement.area == 0.0 && !measurement.category.isEmpty()
            ? tr("n.d.") : QString::number(measurement.area, 'g', 12));
    areaItem->setData(Qt::UserRole, areaItem->text());  // para detectar correcao manual no Salvar
    m_table->setItem(row, ColumnArea, areaItem);
    m_table->setItem(row, ColumnPeakNumber,
        new QTableWidgetItem(measurement.peakNumber ? QString::number(*measurement.peakNumber) : QString()));
    m_table->setItem(row, ColumnWidth, new QTableWidgetItem(optionalToText(measurement.width)));
    m_table->setItem(row, ColumnStartTime, new QTableWidgetItem(optionalToText(measurement.startTime)));
    m_table->setItem(row, ColumnEndTime, new QTableWidgetItem(optionalToText(measurement.endTime)));
    for (const auto &[column, text] : {std::pair{static_cast<int>(ColumnCategory), measurement.category},
             std::pair{static_cast<int>(ColumnSource), measurement.source}}) {
        auto *item = new QTableWidgetItem(text);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        m_table->setItem(row, column, item);
    }
}

int GeochemistryTableWidget::currentOilId() const
{
    return m_oilCombo->currentIndex() >= 0 ? m_oilCombo->currentData().toInt() : -1;
}
