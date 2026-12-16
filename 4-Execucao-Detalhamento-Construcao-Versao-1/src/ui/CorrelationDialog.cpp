#include "CorrelationDialog.h"

#include "CompoundMeasurement.h"
#include "CorrelationRadarChartView.h"
#include "CorrelationResult.h"
#include "CorrelationService.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilRatio.h"
#include "OilService.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QAbstractItemView>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

CorrelationDialog::CorrelationDialog(OilService *oilService, GeochemistryService *geochemistryService,
    CorrelationService *correlationService, int baseOilId, QWidget *parent)
    : QDialog(parent)
    , m_oilService(oilService)
    , m_geochemistryService(geochemistryService)
    , m_correlationService(correlationService)
    , m_baseOilId(baseOilId)
    , m_ratioRadio(nullptr)
    , m_areaRadio(nullptr)
    , m_biomarkerList(nullptr)
    , m_topNSpin(nullptr)
    , m_resultTable(nullptr)
    , m_statusLabel(nullptr)
    , m_radarChart(nullptr)
{
    setupUi();
    populateBiomarkerList();
}

void CorrelationDialog::setupUi()
{
    const std::shared_ptr<Oil> baseOil = m_oilService->getOilById(m_baseOilId);
    const QString baseOilName = baseOil ? baseOil->displayName() : tr("Amostra #%1").arg(m_baseOilId);
    setWindowTitle(tr("Correlacionar com Outras Amostras"));

    // O conteudo (lista + tabela com altura minima real + radar com
    // altura minima real) soma mais do que cabe numa tela baixa (ex.:
    // 1366x768) mesmo com o dialogo pedindo 940px - o gerenciador de
    // janela clampa pro que cabe na tela, e sem scroll o layout ficava
    // espremido (mesmo problema de fundo que ja motivou usar
    // QScrollArea noutras telas do projeto - Estatisticas, Biblioteca).
    // QDialogButtonBox fica FORA do scroll, sempre visivel.
    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget(scrollArea);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(ThemeManager::spacingLG(), ThemeManager::spacingLG(),
        ThemeManager::spacingLG(), ThemeManager::spacingLG());
    layout->setSpacing(ThemeManager::spacing());

    // Contexto, so leitura - o dialogo sempre correlaciona a partir da
    // amostra selecionada em GeochemistryTableWidget quando foi aberto.
    auto *baseOilLabel = new QLabel(tr("Amostra base: %1").arg(baseOilName), this);
    baseOilLabel->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));
    layout->addWidget(baseOilLabel);

    auto *baseRow = new QHBoxLayout();
    baseRow->addWidget(new QLabel(tr("Base:"), this));
    m_ratioRadio = new QRadioButton(tr("Razões"), this);
    m_areaRadio = new QRadioButton(tr("Áreas brutas"), this);
    m_ratioRadio->setChecked(true);
    connect(m_ratioRadio, &QRadioButton::toggled, this, &CorrelationDialog::onBaseChanged);
    connect(m_areaRadio, &QRadioButton::toggled, this, &CorrelationDialog::onBaseChanged);
    baseRow->addWidget(m_ratioRadio);
    baseRow->addWidget(m_areaRadio);
    baseRow->addStretch();
    layout->addLayout(baseRow);

    layout->addWidget(new QLabel(tr("Biomarcadores/fórmulas disponíveis (seleção múltipla):"), this));
    m_biomarkerList = new QListWidget(this);
    m_biomarkerList->setSelectionMode(QAbstractItemView::MultiSelection);
    // O item delegate padrao nao respeita border-bottom via QSS pro
    // estado :selected (confirmado rodando o programa de verdade - a
    // regra em StyleManager nao aparecia) - setSpacing() e' uma
    // propriedade nativa do QListView, nao depende de CSS, e cria um
    // vao de verdade entre linhas mesmo quando varias seguidas estao
    // selecionadas (uso normal: marcar 4-5 biomarcadores pro radar).
    m_biomarkerList->setSpacing(2);
    layout->addWidget(m_biomarkerList, 1);

    auto *searchRow = new QHBoxLayout();
    searchRow->addWidget(new QLabel(tr("Top N:"), this));
    m_topNSpin = new QSpinBox(this);
    m_topNSpin->setRange(1, 50);
    m_topNSpin->setValue(5);
    searchRow->addWidget(m_topNSpin);
    searchRow->addStretch();
    auto *searchButton = new QPushButton(tr("Buscar correlações"), this);
    connect(searchButton, &QPushButton::clicked, this, &CorrelationDialog::onSearchClicked);
    searchRow->addWidget(searchButton);
    layout->addLayout(searchRow);

    m_resultTable = new QTableWidget(this);
    m_resultTable->setColumnCount(ColumnCount);
    m_resultTable->setHorizontalHeaderLabels({
        tr("Amostra Candidata"), tr("Desvio Padrão Relativo Médio (%)"), tr("Biomarcadores Excluídos"),
    });
    // So a 1a coluna (nome, comprimento variavel) estica - as outras duas
    // tinham ficado estreitas demais no modo padrao (Interactive), cortando
    // o proprio cabecalho ("Desvio Padrão Relativo Médio (%)"); ResizeToContents
    // cobre o texto do cabecalho tambem, nao so o conteudo das celulas.
    m_resultTable->horizontalHeader()->setSectionResizeMode(ColumnOil, QHeaderView::Stretch);
    m_resultTable->horizontalHeader()->setSectionResizeMode(ColumnAverageRSD, QHeaderView::ResizeToContents);
    m_resultTable->horizontalHeader()->setSectionResizeMode(ColumnExcludedBiomarkers, QHeaderView::ResizeToContents);
    m_resultTable->verticalHeader()->setVisible(false);
    m_resultTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // Grade completa trocada por listras alternadas - mesmo padrao aplicado
    // em todo QTableWidget do programa (Planejamento.md, Bloco 5).
    m_resultTable->setShowGrid(false);
    m_resultTable->setAlternatingRowColors(true);
    StyleManager::applyCardShadow(m_resultTable);
    // Sem isso a tabela dividia o espaco vertical so pelo fator de stretch
    // (2, contra o 3 do radar/1 da lista) e acabava mostrando so ~1 de 5
    // resultados sem rolar - confirmado rodando uma busca de verdade
    // (Planejamento.md). Cabecalho + 5 linhas de folga, mesmo raciocinio
    // do setMinimumHeight(320) ja usado no radar.
    m_resultTable->setMinimumHeight(200);
    layout->addWidget(m_resultTable, 2);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    // Radar (QPolarChart) - um eixo por biomarcador selecionado, uma
    // serie sobreposta por amostra exibida (base + candidatas). Abaixo da
    // tabela de proposito (Fase 10) - a tabela e' a fonte "oficial" dos
    // numeros (inclusive de qual biomarcador ficou de fora de qual
    // amostra, coluna "Biomarcadores Excluídos"), o radar e' so uma
    // leitura visual complementar.
    layout->addWidget(new QLabel(tr("Radar (valores normalizados por eixo, mín-máx entre as amostras exibidas):"), this));
    m_radarChart = new CorrelationRadarChartView(this);
    m_radarChart->setMinimumHeight(320);
    StyleManager::applyCardShadow(m_radarChart);
    layout->addWidget(m_radarChart, 3);

    // Decisao de como representar biomarcador excluido no radar (ver
    // CorrelationRadarChartView::setResults()): interrompe a linha
    // naquele eixo em vez de plotar 0%, que enganaria insinuando um valor
    // real baixo. Legenda textual explicita disso pro usuario nao
    // precisar adivinhar o motivo de uma linha "quebrada".
    auto *radarCaption = new QLabel(
        tr("Linha interrompida num eixo = biomarcador não disponível para aquela amostra "
           "(ver coluna \"Biomarcadores Excluídos\" na tabela acima)."), this);
    radarCaption->setWordWrap(true);
    radarCaption->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;")
        .arg(ThemeManager::textSecondary().name()));
    layout->addWidget(radarCaption);

    scrollArea->setWidget(content);
    outerLayout->addWidget(scrollArea, 1);

    // Botoes FORA do scroll (margem propria, separados do conteudo) -
    // sempre visiveis, nunca precisam de scroll pra aparecer.
    auto *buttonsRow = new QHBoxLayout();
    buttonsRow->setContentsMargins(ThemeManager::spacingLG(), ThemeManager::spacing(),
        ThemeManager::spacingLG(), ThemeManager::spacingLG());
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    buttonsRow->addWidget(buttons);
    outerLayout->addLayout(buttonsRow);

    // Maior que antes (era 640x560, so tabela) - o radar precisa de
    // espaco vertical de verdade pra ficar legivel, e a tabela nao pode
    // voltar a ter coluna cortada (ja aconteceu antes - ver Capitulo 8).
    // Em telas baixas (ex.: 1366x768) o gerenciador de janela clampa pra
    // caber - o QScrollArea acima e' o que garante que nada fica cortado
    // sem jeito de ver nesse caso, so precisa rolar.
    resize(760, 940);
}

QString CorrelationDialog::selectedBase() const
{
    // Mesmos literais de CorrelationService::findCorrelatedOils() (kBaseRatio/
    // kBaseArea, privados aquele .cpp) - qualquer outro valor devolve lista
    // vazia la, entao precisa bater exatamente. DE PROPOSITO fora do tr()
    // (Fase 11, Planejamento.md - auditoria de strings sem tr()): isto e
    // um valor de PROTOCOLO interno UI->servico, nao texto de tela -
    // traduzir so o lado da UI quebraria a comparacao em CorrelationService
    // silenciosamente (correlacao sempre devolveria vazio em qualquer
    // idioma != portugues). Mesma classe de risco que Oil::type()/status().
    return m_ratioRadio->isChecked() ? QStringLiteral("razão") : QStringLiteral("área");
}

void CorrelationDialog::populateBiomarkerList()
{
    m_biomarkerList->clear();

    QSet<QString> seen;
    if (m_ratioRadio->isChecked()) {
        for (const QString &suggestion : m_geochemistryService->getSuggestedRatios()) {
            if (!seen.contains(suggestion)) {
                seen.insert(suggestion);
                m_biomarkerList->addItem(suggestion);
            }
        }
        for (const OilRatio &ratio : m_geochemistryService->getRatios(m_baseOilId)) {
            if (!seen.contains(ratio.formula)) {
                seen.insert(ratio.formula);
                m_biomarkerList->addItem(ratio.formula);
            }
        }
    } else {
        for (const CompoundMeasurement &compound : m_geochemistryService->getCompounds(m_baseOilId)) {
            if (!seen.contains(compound.compoundName)) {
                seen.insert(compound.compoundName);
                m_biomarkerList->addItem(compound.compoundName);
            }
        }
    }
}

void CorrelationDialog::onBaseChanged()
{
    m_resultTable->setRowCount(0);
    m_statusLabel->clear();
    m_radarChart->clearChart();
    populateBiomarkerList();
}

void CorrelationDialog::onSearchClicked()
{
    const QList<QListWidgetItem *> selectedItems = m_biomarkerList->selectedItems();
    if (selectedItems.isEmpty()) {
        m_statusLabel->setText(tr("Selecione ao menos um biomarcador/fórmula."));
        return;
    }

    QVector<QString> biomarkers;
    for (const QListWidgetItem *item : selectedItems)
        biomarkers.append(item->text());

    const QVector<CorrelationResult> results = m_correlationService->findCorrelatedOils(
        m_baseOilId, biomarkers, selectedBase(), m_topNSpin->value());

    // Ja vem ordenado por averageRSD crescente (CorrelationService) - so
    // exibe na ordem recebida, sem reordenar aqui.
    m_resultTable->setRowCount(results.size());
    for (int row = 0; row < results.size(); ++row) {
        const CorrelationResult &result = results.at(row);
        const std::shared_ptr<Oil> oil = m_oilService->getOilById(result.oilId);
        const QString oilName = oil ? oil->displayName() : tr("Amostra #%1").arg(result.oilId);

        // oilId no UserRole - Oil::displayName() nao e garantido unico
        // (ex.: duas amostras "Iran - Dezful Embayment" distintas em
        // Peters et al. 2005), entao o nome sozinho nao identifica a
        // linha com seguranca.
        auto *oilItem = new QTableWidgetItem(oilName);
        oilItem->setData(Qt::UserRole, result.oilId);
        m_resultTable->setItem(row, ColumnOil, oilItem);
        m_resultTable->setItem(row, ColumnAverageRSD,
            new QTableWidgetItem(QString::number(result.averageRSD, 'f', 2)));
        m_resultTable->setItem(row, ColumnExcludedBiomarkers,
            new QTableWidgetItem(result.excludedBiomarkers.join(QStringLiteral(", "))));
    }

    m_statusLabel->setText(results.isEmpty()
        ? tr("Nenhuma amostra correlata encontrada.")
        : tr("%1 amostra(s) encontrada(s).").arg(results.size()));

    // Radar: sem candidata nenhuma, um radar so com a base normalizaria
    // todo eixo pra 50% (unico valor presente = sem "maior/menor" real -
    // ver CorrelationRadarChartView::normalizePerAxis()), o que pareceria
    // insinuar "todos os valores sao iguais" - falso, e so nao ha nada
    // pra comparar ainda. Mais honesto limpar o radar (status label ja
    // avisa "nenhuma amostra correlata encontrada" acima).
    if (results.isEmpty()) {
        m_radarChart->clearChart();
        return;
    }

    // Amostra base sempre em primeiro (CorrelationRadarChartView nao
    // verifica isso, e so uma convencao de exibicao daqui), depois as
    // candidatas na mesma ordem da tabela (ja ordenadas por averageRSD
    // crescente). valuesForOil() busca os valores brutos da base
    // separadamente - os das candidatas ja vieram computados dentro de
    // findCorrelatedOils() (CorrelationResult::perBiomarkerValue), sem
    // repetir consulta.
    QVector<CorrelationRadarChartView::Series> radarSeries;
    const std::shared_ptr<Oil> baseOil = m_oilService->getOilById(m_baseOilId);
    CorrelationRadarChartView::Series baseSeries;
    baseSeries.name = baseOil ? baseOil->displayName() : tr("Amostra #%1").arg(m_baseOilId);
    baseSeries.values = m_correlationService->valuesForOil(m_baseOilId, biomarkers, selectedBase());
    radarSeries.append(baseSeries);

    for (const CorrelationResult &result : results) {
        const std::shared_ptr<Oil> candidateOil = m_oilService->getOilById(result.oilId);
        CorrelationRadarChartView::Series candidateSeries;
        candidateSeries.name = candidateOil ? candidateOil->displayName() : tr("Amostra #%1").arg(result.oilId);
        candidateSeries.values = result.perBiomarkerValue;
        radarSeries.append(candidateSeries);
    }

    m_radarChart->setResults(biomarkers, radarSeries);
}
