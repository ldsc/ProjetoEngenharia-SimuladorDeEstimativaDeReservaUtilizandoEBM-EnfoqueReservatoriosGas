#include "MergeDatabaseDialog.h"
#include "DatabaseBackup.h"
#include "DatabaseManager.h"
#include "ThemeManager.h"

#include <QAbstractItemView>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

MergeDatabaseDialog::MergeDatabaseDialog(QWidget *parent)
    : QDialog(parent)
    , m_fileLabel(nullptr)
    , m_table(nullptr)
    , m_selectAllButton(nullptr)
    , m_clearSelectionButton(nullptr)
    , m_mergeButton(nullptr)
{
    setupUi();
}

void MergeDatabaseDialog::setupUi()
{
    setWindowTitle(tr("Mesclar Banco de Dados"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingLG(), ThemeManager::spacingLG(),
        ThemeManager::spacingLG(), ThemeManager::spacingLG());
    layout->setSpacing(ThemeManager::spacing());

    auto *introLabel = new QLabel(
        tr("Escolha um arquivo de banco de dados externo e selecione quais amostras trazer "
           "para o banco atual."),
        this);
    introLabel->setWordWrap(true);
    layout->addWidget(introLabel);

    auto *fileRow = new QHBoxLayout();
    auto *selectFileButton = new QPushButton(tr("Selecionar arquivo .db..."), this);
    selectFileButton->setObjectName(QStringLiteral("selectFileButton"));
    connect(selectFileButton, &QPushButton::clicked, this, &MergeDatabaseDialog::onSelectFile);
    fileRow->addWidget(selectFileButton);
    m_fileLabel = new QLabel(tr("Nenhum arquivo selecionado."), this);
    m_fileLabel->setWordWrap(true);
    fileRow->addWidget(m_fileLabel, 1);
    layout->addLayout(fileRow);

    m_table = new QTableWidget(this);
    m_table->setObjectName(QStringLiteral("mergeOilsTable"));
    m_table->setColumnCount(ColumnCount);
    m_table->setHorizontalHeaderLabels(
        {QString(), tr("Nome"), tr("País"), tr("Bacia"), tr("Tipo"), tr("Status")});
    m_table->horizontalHeader()->setSectionResizeMode(ColumnName, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // Grade completa trocada por listras alternadas - mesmo padrao aplicado
    // em todo QTableWidget do programa (Planejamento.md, Bloco 5).
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    layout->addWidget(m_table, 1);

    auto *selectionRow = new QHBoxLayout();
    m_selectAllButton = new QPushButton(tr("Selecionar todos"), this);
    m_selectAllButton->setObjectName(QStringLiteral("selectAllButton"));
    m_clearSelectionButton = new QPushButton(tr("Limpar seleção"), this);
    m_clearSelectionButton->setObjectName(QStringLiteral("clearSelectionButton"));
    connect(m_selectAllButton, &QPushButton::clicked, this, &MergeDatabaseDialog::onSelectAll);
    connect(m_clearSelectionButton, &QPushButton::clicked, this, &MergeDatabaseDialog::onClearSelection);
    selectionRow->addWidget(m_selectAllButton);
    selectionRow->addWidget(m_clearSelectionButton);
    selectionRow->addStretch();
    m_mergeButton = new QPushButton(tr("Mesclar Selecionados"), this);
    m_mergeButton->setObjectName(QStringLiteral("mergeSelectedButton"));
    connect(m_mergeButton, &QPushButton::clicked, this, &MergeDatabaseDialog::onMergeSelected);
    selectionRow->addWidget(m_mergeButton);
    layout->addLayout(selectionRow);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    resize(640, 480);
}

void MergeDatabaseDialog::onSelectFile()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Selecionar Banco de Dados Externo"),
        QString(), tr("Banco de dados (*.db)"));
    if (path.isEmpty())
        return;

    const QVector<MergeOilPreview> preview = m_service.previewOils(path);
    if (preview.isEmpty() && !m_service.lastError().isEmpty()) {
        QMessageBox::warning(this, tr("Erro ao abrir banco"), m_service.lastError());
        return;
    }

    m_externalPath = path;
    m_fileLabel->setText(path);
    populateTable(preview);
}

void MergeDatabaseDialog::populateTable(const QVector<MergeOilPreview> &oils)
{
    m_table->setRowCount(oils.size());
    for (int row = 0; row < oils.size(); ++row) {
        const MergeOilPreview &oil = oils.at(row);

        // id do banco EXTERNO no UserRole - e' o que mergeOils() espera
        // (ver MergeService::mergeOils()), nao um id do banco atual.
        auto *checkItem = new QTableWidgetItem();
        checkItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        checkItem->setCheckState(Qt::Unchecked);
        checkItem->setData(Qt::UserRole, oil.id);
        m_table->setItem(row, ColumnCheck, checkItem);

        m_table->setItem(row, ColumnName, new QTableWidgetItem(oil.name));
        m_table->setItem(row, ColumnCountry, new QTableWidgetItem(oil.country));
        m_table->setItem(row, ColumnBasin, new QTableWidgetItem(oil.basin));
        m_table->setItem(row, ColumnType, new QTableWidgetItem(oil.type));
        m_table->setItem(row, ColumnStatus, new QTableWidgetItem(oil.status));
    }
}

void MergeDatabaseDialog::onSelectAll()
{
    for (int row = 0; row < m_table->rowCount(); ++row)
        m_table->item(row, ColumnCheck)->setCheckState(Qt::Checked);
}

void MergeDatabaseDialog::onClearSelection()
{
    for (int row = 0; row < m_table->rowCount(); ++row)
        m_table->item(row, ColumnCheck)->setCheckState(Qt::Unchecked);
}

QList<int> MergeDatabaseDialog::selectedIds() const
{
    QList<int> ids;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        QTableWidgetItem *item = m_table->item(row, ColumnCheck);
        if (item->checkState() == Qt::Checked)
            ids.append(item->data(Qt::UserRole).toInt());
    }
    return ids;
}

void MergeDatabaseDialog::onMergeSelected()
{
    const QList<int> ids = selectedIds();
    if (ids.isEmpty()) {
        QMessageBox::information(this, tr("Mesclar Banco de Dados"), tr("Selecione ao menos uma amostra."));
        return;
    }

    const auto confirmReply = QMessageBox::question(this, tr("Mesclar Banco de Dados"),
        tr("Mesclar %1 amostra(s) selecionada(s) para o banco atual?").arg(ids.size()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (confirmReply != QMessageBox::Yes)
        return;

    if (!backupDatabase(DatabaseManager::instance().getDatabase(), QStringLiteral("mesclagem"))) {
        QMessageBox::warning(this, windowTitle(), backupFailureMessage());
        return;
    }
    const MergeResult result = m_service.mergeOils(m_externalPath, ids);
    if (result.mergedCount == 0 && !m_service.lastError().isEmpty()) {
        QMessageBox::warning(this, tr("Erro ao mesclar"), m_service.lastError());
        return;
    }

    QString summary = tr("%1 amostra(s) mesclada(s) com sucesso.").arg(result.mergedCount);
    if (!result.renamed.isEmpty()) {
        summary += QStringLiteral("\n\n") + tr("Renomeadas por já existir uma amostra com o mesmo nome:");
        for (auto it = result.renamed.constBegin(); it != result.renamed.constEnd(); ++it)
            summary += QStringLiteral("\n") + it.key() + QStringLiteral(" → ") + it.value();
    }
    QMessageBox::information(this, tr("Mesclagem Concluída"), summary);

    // So aceita (fecha com Accepted) depois de uma mesclagem bem
    // sucedida - MainWindow::onMergeDatabase() so atualiza a Biblioteca
    // quando o dialogo fecha assim, nao ao clicar em "Fechar" sem
    // mesclar nada.
    accept();
}
