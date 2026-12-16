#include "ReportsWidget.h"

#include "ExportService.h"
#include "Oil.h"
#include "OilService.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
// Ordem dos itens de m_reportTypeCombo - usada tanto pra montar o combo
// quanto pra decidir o que exportar em onExportClicked().
enum ReportType {
    kReportListCsv = 0,
    kReportListJson,
    kReportComparison,
    kReportStatistical,
};

// getSaveFileName nao garante a extensao do filtro em toda plataforma -
// completa na mao se o usuario nao digitou.
QString ensureExtension(QString path, const QString &extension)
{
    if (!path.endsWith(QLatin1Char('.') + extension, Qt::CaseInsensitive))
        path += QLatin1Char('.') + extension;
    return path;
}
}

ReportsWidget::ReportsWidget(OilService *oilService, ExportService *exportService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_exportService(exportService)
    , m_reportTypeCombo(nullptr)
    , m_selectorStack(nullptr)
    , m_listSampleCombo(nullptr)
    , m_comparisonComboA(nullptr)
    , m_comparisonComboB(nullptr)
{
    setupUi();
    populateCombos();
}

void ReportsWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    layout->setSpacing(ThemeManager::spacing());

    auto *title = new QLabel(tr("Relatórios"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    layout->addWidget(title);

    // Formulario num cartao no topo, com uma descricao do que cada tipo
    // gera - antes os campos ficavam soltos no meio de uma pagina vazia,
    // sem dizer o que sai em cada opcao.
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("reportCard"));
    // Paginas do QStackedWidget transparentes - herdavam o fundo cinza da
    // janela (QSS global "QWidget { background-color }") e apareciam como
    // uma faixa cinza dentro do cartao branco.
    card->setStyleSheet(StyleManager::cardStyleSheet(card->objectName())
        + QStringLiteral(" #reportCard QStackedWidget, #reportCard QStackedWidget > QWidget,"
                         " #reportCard QLabel { background-color: transparent; border: none; }"));
    card->setMaximumWidth(820);
    auto *formLayout = new QVBoxLayout(card);
    formLayout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    formLayout->setSpacing(ThemeManager::spacing());
    layout->addWidget(card);
    layout->addStretch(1);

    auto *typeRow = new QHBoxLayout();
    m_reportTypeCombo = new QComboBox(this);
    m_reportTypeCombo->addItem(tr("Lista de Óleos (CSV)"));
    m_reportTypeCombo->addItem(tr("Lista de Óleos (JSON)"));
    m_reportTypeCombo->addItem(tr("Comparação entre Duas Amostras"));
    m_reportTypeCombo->addItem(tr("Estatístico do Conjunto"));
    connect(m_reportTypeCombo, &QComboBox::currentIndexChanged, this, &ReportsWidget::onReportTypeChanged);

    typeRow->addWidget(new QLabel(tr("Tipo de relatório:"), this));
    typeRow->addWidget(m_reportTypeCombo, 1);
    formLayout->addLayout(typeRow);

    m_descriptionLabel = new QLabel(this);
    m_descriptionLabel->setWordWrap(true);
    m_descriptionLabel->setStyleSheet(QStringLiteral("color: %1; border: none;").arg(ThemeManager::textSecondary().name()));
    formLayout->addWidget(m_descriptionLabel);

    m_selectorStack = new QStackedWidget(this);

    // Pagina 0: lista - uma amostra especifica ou todas (item "Todas as
    // amostras" adicionado em populateCombos()).
    auto *listPage = new QWidget(this);
    auto *listLayout = new QHBoxLayout(listPage);
    listLayout->setContentsMargins(0, 0, 0, 0);
    m_listSampleCombo = new QComboBox(listPage);
    listLayout->addWidget(new QLabel(tr("Amostra(s):"), listPage));
    listLayout->addWidget(m_listSampleCombo);
    listLayout->addStretch();
    m_selectorStack->addWidget(listPage);

    // Pagina 1: comparacao - duas amostras, mesmo padrao de ComparisonWidget.
    auto *comparisonPage = new QWidget(this);
    auto *comparisonLayout = new QHBoxLayout(comparisonPage);
    comparisonLayout->setContentsMargins(0, 0, 0, 0);
    m_comparisonComboA = new QComboBox(comparisonPage);
    m_comparisonComboB = new QComboBox(comparisonPage);
    comparisonLayout->addWidget(new QLabel(tr("Amostra A:"), comparisonPage));
    comparisonLayout->addWidget(m_comparisonComboA);
    comparisonLayout->addWidget(new QLabel(tr("Amostra B:"), comparisonPage));
    comparisonLayout->addWidget(m_comparisonComboB);
    comparisonLayout->addStretch();
    m_selectorStack->addWidget(comparisonPage);

    // Pagina 2: estatistico - sempre o conjunto todo, sem selecao.
    auto *statisticalPage = new QWidget(this);
    auto *statisticalLayout = new QHBoxLayout(statisticalPage);
    statisticalLayout->setContentsMargins(0, 0, 0, 0);
    statisticalLayout->addWidget(new QLabel(tr("Serão incluídas todas as amostras cadastradas."), statisticalPage));
    statisticalLayout->addStretch();
    m_selectorStack->addWidget(statisticalPage);

    // QStackedWidget sem restricao de altura crescia bem alem do
    // necessario pra uma unica linha de combo (confirmado rodando o
    // programa de verdade - "Amostra(s):" aparecia flutuando no meio da
    // pagina, nao logo abaixo de "Tipo de relatório") - cada pagina e' so
    // um QHBoxLayout de uma linha, entao o proprio conteudo (widget
    // centralizado verticalmente dentro do espaco extra que o stack
    // reivindicava) e' o que ficava "solto". Fixed trava a altura no
    // sizeHint() da maior pagina, sem crescer a toa.
    m_selectorStack->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    formLayout->addWidget(m_selectorStack);

    // Botao logo abaixo dos campos (esquerda, nao direita) - antes ficava
    // isolado no canto inferior direito, longe dos campos que ele se
    // refere (Planejamento.md).
    auto *exportRow = new QHBoxLayout();
    auto *exportButton = new QPushButton(tr("Salvar Relatório..."), this);
    connect(exportButton, &QPushButton::clicked, this, &ReportsWidget::onExportClicked);
    exportRow->addWidget(exportButton);
    exportRow->addStretch();
    formLayout->addLayout(exportRow);

    onReportTypeChanged(m_reportTypeCombo->currentIndex());
}

void ReportsWidget::refresh()
{
    populateCombos();
}

void ReportsWidget::populateCombos()
{
    m_listSampleCombo->clear();
    m_comparisonComboA->clear();
    m_comparisonComboB->clear();

    m_listSampleCombo->addItem(tr("Todas as amostras"), -1);

    for (const auto &oil : m_oilService->getAllOils()) {
        m_listSampleCombo->addItem(oil->displayName(), oil->id());
        m_comparisonComboA->addItem(oil->displayName(), oil->id());
        m_comparisonComboB->addItem(oil->displayName(), oil->id());
    }
}

void ReportsWidget::onReportTypeChanged(int index)
{
    switch (index) {
    case kReportListCsv:
        m_selectorStack->setCurrentIndex(0);
        m_descriptionLabel->setText(tr("Planilha (CSV) com os dados cadastrais das amostras - abre no Excel ou "
                                       "LibreOffice. Escolha uma amostra ou todas."));
        break;
    case kReportListJson:
        m_selectorStack->setCurrentIndex(0);
        m_descriptionLabel->setText(tr("Os mesmos dados da lista em JSON, para usar em scripts (Python, R)."));
        break;
    case kReportComparison:
        m_selectorStack->setCurrentIndex(1);
        m_descriptionLabel->setText(tr("PDF com os dados cadastrais das duas amostras, o índice de similaridade e a "
                                       "diferença em cada campo."));
        break;
    default:
        m_selectorStack->setCurrentIndex(2);
        m_descriptionLabel->setText(tr("PDF com o resumo do conjunto: estatísticas de grau API e profundidade (média, "
                                       "desvio, mínimo, máximo) e a distribuição por país, tipo e status."));
        break;
    }
}

QVector<std::shared_ptr<Oil>> ReportsWidget::selectedListOils()
{
    // Indice 0 e o item "Todas as amostras" (data == -1) - qualquer outro
    // indice e uma amostra especifica.
    if (m_listSampleCombo->currentIndex() <= 0)
        return m_oilService->getAllOils();

    QVector<std::shared_ptr<Oil>> result;
    if (const auto oil = m_oilService->getOilById(m_listSampleCombo->currentData().toInt()))
        result.append(oil);
    return result;
}

void ReportsWidget::onExportClicked()
{
    const int reportType = m_reportTypeCombo->currentIndex();

    if (reportType == kReportListCsv || reportType == kReportListJson) {
        const QVector<std::shared_ptr<Oil>> oils = selectedListOils();
        if (oils.isEmpty()) {
            QMessageBox::warning(this, tr("Relatórios"), tr("Nenhuma amostra disponível para exportar."));
            return;
        }

        const bool isCsv = (reportType == kReportListCsv);
        QString path = QFileDialog::getSaveFileName(this, tr("Salvar Relatório"), QString(),
            isCsv ? tr("CSV (*.csv)") : tr("JSON (*.json)"));
        if (path.isEmpty())
            return;
        path = ensureExtension(path, isCsv ? QStringLiteral("csv") : QStringLiteral("json"));

        const bool ok = isCsv ? m_exportService->exportOilsToCSV(oils, path)
                               : m_exportService->exportOilsToJSON(oils, path);
        reportResult(ok, path);
        return;
    }

    if (reportType == kReportComparison) {
        if (m_comparisonComboA->currentIndex() < 0 || m_comparisonComboB->currentIndex() < 0) {
            QMessageBox::warning(this, tr("Relatórios"), tr("Selecione as duas amostras para comparar."));
            return;
        }
        const auto oilA = m_oilService->getOilById(m_comparisonComboA->currentData().toInt());
        const auto oilB = m_oilService->getOilById(m_comparisonComboB->currentData().toInt());
        if (!oilA || !oilB) {
            QMessageBox::warning(this, tr("Relatórios"), tr("Não foi possível carregar as amostras selecionadas."));
            return;
        }

        QString path = QFileDialog::getSaveFileName(this, tr("Salvar Relatório"), QString(), tr("PDF (*.pdf)"));
        if (path.isEmpty())
            return;
        path = ensureExtension(path, QStringLiteral("pdf"));

        reportResult(m_exportService->exportComparisonReport(*oilA, *oilB, path), path);
        return;
    }

    // kReportStatistical
    const QVector<std::shared_ptr<Oil>> oils = m_oilService->getAllOils();
    if (oils.isEmpty()) {
        QMessageBox::warning(this, tr("Relatórios"), tr("Nenhuma amostra cadastrada para gerar o relatório estatístico."));
        return;
    }

    QString path = QFileDialog::getSaveFileName(this, tr("Salvar Relatório"), QString(), tr("PDF (*.pdf)"));
    if (path.isEmpty())
        return;
    path = ensureExtension(path, QStringLiteral("pdf"));

    reportResult(m_exportService->exportStatisticalReport(oils, path), path);
}

void ReportsWidget::reportResult(bool ok, const QString &path)
{
    if (ok) {
        QMessageBox::information(this, tr("Relatórios"),
            tr("Relatório exportado com sucesso em:\n%1").arg(path));
    } else {
        QMessageBox::critical(this, tr("Relatórios"),
            tr("Falha ao exportar o relatório.\n%1").arg(m_exportService->lastError()));
    }
}
