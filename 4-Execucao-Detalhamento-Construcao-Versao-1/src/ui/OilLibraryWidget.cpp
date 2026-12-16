#include "OilLibraryWidget.h"

#include "Oil.h"
#include "OilFilter.h"
#include "ChromatogramRun.h"
#include "ImportChromatogramsDialog.h"
#include "OilSheetDialog.h"
#include "ProfileIntegrationService.h"
#include "OilService.h"
#include "ThemeManager.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
enum Column { ColName, ColCountry, ColBasin, ColFormation, ColType, ColApi, ColYear, ColOperator, ColTechnique, ColCount };

// Item "Todos" de um combo de filtro guarda "" como data - mesmo neutro
// que OilFilter::country/type/status usam pra "sem criterio" (isEmpty()).
void addFilterOptions(QComboBox *combo, const QString &allLabel, const QVector<QString> &values)
{
    combo->clear();
    combo->addItem(allLabel, QString());
    for (const QString &value : values)
        combo->addItem(value, value);
}
}

OilLibraryWidget::OilLibraryWidget(OilService *oilService, GeochemistryService *geochemistryService,
    ProfileIntegrationService *integrationService, SampleGroupService *groupService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_geochemistryService(geochemistryService)
    , m_integrationService(integrationService)
    , m_groupService(groupService)
    , m_operatorCombo(nullptr)
    , m_yearCombo(nullptr)
    , m_searchEdit(nullptr)
    , m_typeCombo(nullptr)
    , m_statusCombo(nullptr)
    , m_table(nullptr)
    , m_countLabel(nullptr)
    , m_sheet(nullptr)
    , m_sheetName(nullptr)
    , m_sheetType(nullptr)
    , m_sheetForm(nullptr)
    , m_detailsButton(nullptr)
    , m_editButton(nullptr)
    , m_deleteButton(nullptr)
{
    setupUi();
    populateFilterCombos();
    applyFilters();
}

void OilLibraryWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    layout->setSpacing(ThemeManager::spacing());

    auto *toolbar = new QHBoxLayout();
    auto *title = new QLabel(tr("Biblioteca de Amostras"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    // Sem botao "Atualizar" - OilService::oilsChanged() (OilService.h)
    // ja chama refresh() sozinho a cada addOil/updateOil/deleteOil bem-
    // sucedido (MainWindow::refreshAllTabs(), conectado em
    // MainWindow::setupUi()), removido por ficar redundante depois disso
    // (validado com dado real antes de remover, nao so assumido).
    auto *addButton = new QPushButton(tr("+ Nova Amostra"), this);
    connect(addButton, &QPushButton::clicked, this, &OilLibraryWidget::onAddClicked);
    auto *importButton = new QPushButton(tr("Importar cromatogramas FID/MS (pastas ou arquivos)..."), this);
    importButton->setToolTip(tr("Lê as pastas .D do equipamento e reconhece cada amostra pelo nome gravado. "
                                "Para anexar a uma amostra específica, use a ficha dela (aba Cromatogramas)."));
    connect(importButton, &QPushButton::clicked, this, &OilLibraryWidget::onImportClicked);
    toolbar->addWidget(title);
    toolbar->addStretch();
    toolbar->addWidget(importButton);
    toolbar->addWidget(addButton);
    layout->addLayout(toolbar);

    // Busca livre (nome/pais/bacia/formacao) + combos de tipo/status -
    // ver applyFilters() pra como os dois se combinam.
    auto *filterBar = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("Buscar por nome, país, bacia ou formação..."));
    connect(m_searchEdit, &QLineEdit::textChanged, this, &OilLibraryWidget::applyFilters);
    filterBar->addWidget(m_searchEdit, 1);

    m_typeCombo = new QComboBox(this);
    connect(m_typeCombo, &QComboBox::currentIndexChanged, this, &OilLibraryWidget::applyFilters);
    filterBar->addWidget(m_typeCombo);

    m_statusCombo = new QComboBox(this);
    connect(m_statusCombo, &QComboBox::currentIndexChanged, this, &OilLibraryWidget::applyFilters);
    filterBar->addWidget(m_statusCombo);

    // Operador e ano da analise (das injecoes importadas): para amostras
    // antigas, sem planilha, e' o jeito pratico de agrupar.
    m_operatorCombo = new QComboBox(this);
    connect(m_operatorCombo, &QComboBox::currentIndexChanged, this, &OilLibraryWidget::applyFilters);
    filterBar->addWidget(m_operatorCombo);
    m_yearCombo = new QComboBox(this);
    connect(m_yearCombo, &QComboBox::currentIndexChanged, this, &OilLibraryWidget::applyFilters);
    filterBar->addWidget(m_yearCombo);

    layout->addLayout(filterBar);

    m_countLabel = new QLabel(this);
    m_countLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(ThemeManager::textSecondary().name()));
    layout->addWidget(m_countLabel);

    auto *split = new QSplitter(Qt::Horizontal, this);
    split->setChildrenCollapsible(false);

    m_table = new QTableWidget(0, ColCount, split);
    m_table->setHorizontalHeaderLabels({ tr("Amostra"), tr("País"), tr("Bacia"), tr("Formação"), tr("Tipo"),
        tr("API [°]"), tr("Ano"), tr("Operador"), tr("Técnica") });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setSortingEnabled(true);
    m_table->sortByColumn(ColName, Qt::AscendingOrder);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(24);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->setColumnWidth(ColName, 300);
    m_table->setColumnWidth(ColCountry, 100);
    m_table->setColumnWidth(ColBasin, 150);
    m_table->setColumnWidth(ColFormation, 150);
    m_table->setColumnWidth(ColType, 100);
    m_table->setColumnWidth(ColApi, 70);
    m_table->setColumnWidth(ColYear, 60);
    m_table->setColumnWidth(ColOperator, 110);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &OilLibraryWidget::onSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (auto *item = m_table->item(row, ColName))
            onDetailsRequested(item->data(Qt::UserRole).toInt());
    });

    // Painel de ficha da amostra selecionada.
    m_sheet = new QFrame(split);
    m_sheet->setObjectName(QStringLiteral("sheetPanel"));
    m_sheet->setStyleSheet(QStringLiteral("QFrame#sheetPanel { background-color: %1; border: 1px solid %2; }")
                               .arg(ThemeManager::surface().name(), ThemeManager::border().name()));
    m_sheet->setMinimumWidth(280);
    m_sheet->setMaximumWidth(380);
    auto *sheetLayout = new QVBoxLayout(m_sheet);
    sheetLayout->setContentsMargins(12, 12, 12, 12);
    m_sheetName = new QLabel(m_sheet);
    m_sheetName->setWordWrap(true);
    m_sheetName->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 600; border: none;"));
    sheetLayout->addWidget(m_sheetName);
    m_sheetType = new QLabel(m_sheet);
    m_sheetType->setStyleSheet(QStringLiteral("border: none;"));
    sheetLayout->addWidget(m_sheetType, 0, Qt::AlignLeft);
    m_sheetForm = new QFormLayout();
    m_sheetForm->setLabelAlignment(Qt::AlignLeft);
    m_sheetForm->setHorizontalSpacing(12);
    sheetLayout->addLayout(m_sheetForm);
    sheetLayout->addStretch();
    m_detailsButton = new QPushButton(tr("Abrir ficha"), m_sheet);
    connect(m_detailsButton, &QPushButton::clicked, this, [this] { onDetailsRequested(currentOilId()); });
    sheetLayout->addWidget(m_detailsButton);
    auto *buttonRow = new QHBoxLayout();
    const QString secondary = QStringLiteral(
        "QPushButton { background-color: transparent; color: %1; border: 1px solid %2; }"
        "QPushButton:hover { background-color: %3; }")
        .arg(ThemeManager::textPrimary().name(), ThemeManager::border().name(), ThemeManager::background().name());
    m_editButton = new QPushButton(tr("Editar"), m_sheet);
    m_editButton->setStyleSheet(secondary);
    connect(m_editButton, &QPushButton::clicked, this, [this] { onEditRequested(currentOilId()); });
    m_deleteButton = new QPushButton(tr("Excluir"), m_sheet);
    m_deleteButton->setStyleSheet(QString(secondary).replace(QStringLiteral("color: ") + ThemeManager::textPrimary().name(),
        QStringLiteral("color: ") + (ThemeManager::isDarkMode() ? QStringLiteral("#FF6961") : QStringLiteral("#D70015"))));
    connect(m_deleteButton, &QPushButton::clicked, this, [this] { onDeleteRequested(currentOilId()); });
    buttonRow->addWidget(m_editButton);
    buttonRow->addWidget(m_deleteButton);
    sheetLayout->addLayout(buttonRow);

    split->addWidget(m_table);
    split->addWidget(m_sheet);
    split->setStretchFactor(0, 1);
    split->setStretchFactor(1, 0);
    layout->addWidget(split, 1);
    onSelectionChanged();
}

void OilLibraryWidget::refresh()
{
    populateFilterCombos();
    applyFilters();
}

void OilLibraryWidget::populateFilterCombos()
{
    // Bloqueia sinais durante o repopular - addItem() dispara
    // currentIndexChanged() a cada chamada, o que chamaria applyFilters()
    // repetidas vezes com o combo ainda incompleto.
    const QSignalBlocker typeBlocker(m_typeCombo);
    const QSignalBlocker statusBlocker(m_statusCombo);
    const QSignalBlocker operatorBlocker(m_operatorCombo);
    const QSignalBlocker yearBlocker(m_yearCombo);
    loadAnalysisInfo();
    const QString previousOperator = m_operatorCombo->currentData().toString();
    const QString previousYear = m_yearCombo->currentData().toString();
    addFilterOptions(m_operatorCombo, tr("Todos os operadores"), m_integrationService->availableOperators());
    QSet<int> yearSet;
    for (int y : m_years)
        if (y > 0)
            yearSet.insert(y);
    QVector<QString> years;
    for (int y : yearSet)
        years.append(QString::number(y));
    std::sort(years.begin(), years.end(), std::greater<QString>());
    addFilterOptions(m_yearCombo, tr("Todos os anos de análise"), years);
    m_operatorCombo->setCurrentIndex(std::max(0, m_operatorCombo->findData(previousOperator)));
    m_yearCombo->setCurrentIndex(std::max(0, m_yearCombo->findData(previousYear)));

    const QString previousType = m_typeCombo->currentData().toString();
    const QString previousStatus = m_statusCombo->currentData().toString();

    addFilterOptions(m_typeCombo, tr("Todos os tipos"), m_oilService->getAvailableTypes());
    addFilterOptions(m_statusCombo, tr("Todos os status"), m_oilService->getAvailableStatuses());

    const int typeIndex = m_typeCombo->findData(previousType);
    m_typeCombo->setCurrentIndex(typeIndex >= 0 ? typeIndex : 0);
    const int statusIndex = m_statusCombo->findData(previousStatus);
    m_statusCombo->setCurrentIndex(statusIndex >= 0 ? statusIndex : 0);
}

void OilLibraryWidget::applyFilters()
{
    OilFilter filter;
    filter.type = m_typeCombo->currentData().toString();
    filter.status = m_statusCombo->currentData().toString();

    QVector<std::shared_ptr<Oil>> results = m_oilService->getOilsFiltered(filter);

    const QString operatorName = m_operatorCombo->currentData().toString();
    const int year = m_yearCombo->currentData().toString().toInt();
    if (!operatorName.isEmpty() || year > 0) {
        QVector<std::shared_ptr<Oil>> kept;
        for (const auto &oil : results)
            if ((operatorName.isEmpty() || m_operators.value(oil->id()).contains(operatorName))
                && (year <= 0 || m_years.value(oil->id()) == year))
                kept.append(oil);
        results = kept;
    }

    // Texto livre combina por intersecao de id com searchOils() - reusa a
    // logica de busca do service (mesmos campos de OilService::searchOils)
    // em vez de duplica-la aqui.
    const QString term = m_searchEdit->text().trimmed();
    if (!term.isEmpty()) {
        const QVector<std::shared_ptr<Oil>> searched = m_oilService->searchOils(term);
        QSet<int> searchedIds;
        for (const auto &oil : searched)
            searchedIds.insert(oil->id());

        QVector<std::shared_ptr<Oil>> combined;
        for (const auto &oil : results) {
            if (searchedIds.contains(oil->id()))
                combined.append(oil);
        }
        results = combined;
    }

    const int keepId = currentOilId();
    m_table->setSortingEnabled(false);
    m_table->setRowCount(0);
    m_table->setRowCount(results.size());
    int row = 0;
    for (const auto &oil : results) {
        auto text = [](const QString &s) { return new QTableWidgetItem(s); };
        auto *name = text(oil->displayName());
        name->setData(Qt::UserRole, oil->id());
        m_table->setItem(row, ColName, name);
        m_table->setItem(row, ColCountry, text(oil->country()));
        m_table->setItem(row, ColBasin, text(oil->basin()));
        m_table->setItem(row, ColFormation, text(oil->formation()));
        auto *type = text(oil->type());
        type->setForeground(ThemeManager::colorForOilType(oil->type()));
        m_table->setItem(row, ColType, type);
        auto *api = new QTableWidgetItem();
        if (oil->apiGravity())
            api->setData(Qt::DisplayRole, QString::number(*oil->apiGravity(), 'f', 1).toDouble());
        api->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(row, ColApi, api);
        auto *year = new QTableWidgetItem();
        if (m_years.value(oil->id()) > 0)
            year->setData(Qt::DisplayRole, m_years.value(oil->id()));
        year->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(row, ColYear, year);
        m_table->setItem(row, ColOperator, text(m_operators.value(oil->id()).join(QStringLiteral(", "))));
        m_table->setItem(row, ColTechnique, text(m_techniques.value(oil->id()).join(QStringLiteral(", "))));
        ++row;
    }
    m_table->setSortingEnabled(true);
    m_countLabel->setText(tr("%1 de %2 amostras").arg(results.size()).arg(m_oilService->getAllOils().size()));

    // Mantem a selecao anterior, se a amostra ainda estiver na lista.
    for (int r = 0; r < m_table->rowCount(); ++r) {
        if (m_table->item(r, ColName)->data(Qt::UserRole).toInt() == keepId) {
            m_table->selectRow(r);
            break;
        }
    }
    onSelectionChanged();
}

int OilLibraryWidget::currentOilId() const
{
    const int row = m_table->currentRow();
    if (row < 0 || !m_table->item(row, ColName) || m_table->selectedItems().isEmpty())
        return -1;
    return m_table->item(row, ColName)->data(Qt::UserRole).toInt();
}

void OilLibraryWidget::onSelectionChanged()
{
    while (m_sheetForm->rowCount() > 0)
        m_sheetForm->removeRow(0);
    const int id = currentOilId();
    const std::shared_ptr<Oil> oil = id >= 0 ? m_oilService->getOilById(id) : nullptr;
    const bool has = oil != nullptr;
    m_detailsButton->setEnabled(has);
    m_editButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
    if (!has) {
        m_sheetName->setText(tr("Selecione uma amostra na lista."));
        m_sheetType->hide();
        return;
    }
    m_sheetName->setText(oil->displayName());
    m_sheetType->setVisible(!oil->type().isEmpty());
    m_sheetType->setText(oil->type());
    m_sheetType->setStyleSheet(QStringLiteral(
        "background-color: %1; color: white; font-size: 12px; font-weight: 600; border-radius: 3px; padding: 2px 8px;")
            .arg(ThemeManager::colorForOilType(oil->type()).name()));
    auto add = [this](const QString &label, const QString &value) {
        if (value.isEmpty())
            return;
        auto *l = new QLabel(label, m_sheet);
        l->setStyleSheet(QStringLiteral("color: %1; border: none;").arg(ThemeManager::textSecondary().name()));
        auto *v = new QLabel(value, m_sheet);
        v->setWordWrap(true);
        v->setStyleSheet(QStringLiteral("border: none;"));
        m_sheetForm->addRow(l, v);
    };
    add(tr("País"), oil->country());
    add(tr("Bacia"), oil->basin());
    add(tr("Formação"), oil->formation());
    add(tr("Status"), oil->status());
    if (oil->depth())
        add(tr("Profundidade"), tr("%1 m").arg(*oil->depth(), 0, 'f', 1));
    if (oil->apiGravity())
        add(tr("Grau API"), tr("%1°").arg(*oil->apiGravity(), 0, 'f', 1));
    add(tr("Operador"), m_operators.value(id).join(QStringLiteral(", ")));
    if (m_years.value(id) > 0)
        add(tr("Ano da análise"), QString::number(m_years.value(id)));
    add(tr("Técnicas"), m_techniques.value(id).join(QStringLiteral(", ")));
}

void OilLibraryWidget::onAddClicked()
{
    OilSheetDialog dialog(m_oilService, m_geochemistryService, m_integrationService, m_groupService, nullptr, this);
    dialog.exec();
    refresh();
}

void OilLibraryWidget::loadAnalysisInfo()
{
    m_operators = m_integrationService->operatorsByOil();
    m_years = m_integrationService->latestYearByOil();
    m_techniques.clear();
    for (const ChromatogramRun &run : m_integrationService->getAllRuns())
        if (run.isSelected) {
            const QString label = run.fraction.isEmpty() ? run.technique : run.technique + QLatin1Char(' ') + run.fraction;
            if (!m_techniques[run.oilId].contains(label))
                m_techniques[run.oilId].append(label);
        }
    for (QStringList &list : m_techniques)
        list.sort();
}

void OilLibraryWidget::onImportClicked()
{
    ImportChromatogramsDialog dialog(m_integrationService, this);
    dialog.exec();
    refresh();
}

void OilLibraryWidget::onDetailsRequested(int oilId)
{
    showDetails(oilId);
}

void OilLibraryWidget::onEditRequested(int oilId)
{
    const std::shared_ptr<Oil> oil = m_oilService->getOilById(oilId);
    if (!oil)
        return;

    OilSheetDialog dialog(m_oilService, m_geochemistryService, m_integrationService, m_groupService, oil, this);
    dialog.exec();
    refresh();
}

void OilLibraryWidget::onDeleteRequested(int oilId)
{
    const std::shared_ptr<Oil> oil = m_oilService->getOilById(oilId);
    if (!oil)
        return;

    // Avisa explicitamente sobre o cascade (compound_measurements/
    // oil_ratios/oil_classifications tem ON DELETE CASCADE em oil_id no
    // schema - ver DatabaseManager) antes de chamar OilService::deleteOil().
    const auto reply = QMessageBox::warning(this, tr("Excluir amostra"),
        tr("Excluir a amostra \"%1\"? Esta ação também remove permanentemente "
           "os compostos, razões diagnósticas e a classificação associados a "
           "ela. Não é possível desfazer.")
            .arg(oil->displayName()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply != QMessageBox::Yes)
        return;

    if (!m_oilService->deleteOil(oilId)) {
        QMessageBox::warning(this, tr("Erro ao excluir"), m_oilService->lastError());
        return;
    }

    refresh();
}

void OilLibraryWidget::showDetails(int oilId)
{
    const std::shared_ptr<Oil> oil = m_oilService->getOilById(oilId);
    if (!oil)
        return;
    OilSheetDialog dialog(m_oilService, m_geochemistryService, m_integrationService, m_groupService, oil, this);
    dialog.setCurrentTab(OilSheetDialog::ChromatogramsTab);
    dialog.exec();
    refresh();
}
